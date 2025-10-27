#include "server/WorkerSession.hpp"
#include <sstream>
#include <vector>
#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#else
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#endif

namespace server {

WorkerSession::WorkerSession(net::TcpSocket sock, core::ThreadPool& pool)
    : m_sock(std::move(sock))
    , m_pool(pool)
{
}

WorkerSession::~WorkerSession() {
    stop();
}

bool WorkerSession::isAlive() const {
    return m_running.load();
}

void WorkerSession::start() {
    m_running.store(true);
    m_thread = std::thread([self = shared_from_this()](){
        self->sessionLoop();
    });
}

void WorkerSession::stop() {
    bool expected = true;
    if (!m_running.compare_exchange_strong(expected, false)) {
        return;
    }

    m_sock.close();

    if (m_thread.joinable()) {
        m_thread.join();
    }
}

static std::string trimRight(const std::string& s) {
    std::size_t end = s.find_last_not_of("\r\n");
    if (end == std::string::npos) return "";
    return s.substr(0, end + 1);
}

void WorkerSession::sessionLoop() {
    util::Logger::instance().log(util::Logger::Level::Info,
        "Session start fd=" + std::to_string(m_sock.fd()));

    std::string incomingBuffer;
    incomingBuffer.reserve(4096);

    while (m_running.load()) {
        uint8_t buf[1024];
        try {
            auto [status, n] = m_sock.recv(buf, sizeof(buf));
            if (status == net::RecvStatus::Closed) {
                break;
            }
            if (status == net::RecvStatus::NoData) {
#ifdef _WIN32
                Sleep(10);
#else
                usleep(10 * 1000);
#endif
                continue;
            }
            if (status == net::RecvStatus::Data && n > 0) {
                incomingBuffer.append(reinterpret_cast<const char*>(buf), n);

                // process complete lines (terminated by '\n')
                for (;;) {
                    auto pos = incomingBuffer.find('\n');
                    if (pos == std::string::npos) break;

                    std::string line = incomingBuffer.substr(0, pos);
                    incomingBuffer.erase(0, pos + 1);

                    line = trimRight(line);

                    // capture weak_ptr to avoid keeping session alive forever due to queued jobs
                    auto weakSelf = std::weak_ptr<WorkerSession>(shared_from_this());

                    m_pool.submit([weakSelf, line]() {
                        if (auto self = weakSelf.lock()) {
                            std::string resp = self->handleRequestLine(line);
                            if (!resp.empty()) {
                                // append newline for client readability
                                resp.push_back('\n');
                                self->m_sock.send(resp);
                            }
                        }
                    });
                }
            }
        } catch (...) {
            break;
        }
    }

    m_running.store(false);
    m_sock.close();

    util::Logger::instance().log(util::Logger::Level::Info,
        "Session end fd=" + std::to_string(m_sock.fd()));
}

// helper: parse "ADD a b" / "MUL a b" / "ECHO rest..."
bool WorkerSession::parseTwoInts(const std::string& s, long& a, long& b) {
    std::istringstream iss(s);
    if (!(iss >> a)) return false;
    if (!(iss >> b)) return false;
    return true;
}

std::string WorkerSession::handleRequestLine(const std::string& line) {
    if (line.empty()) {
        return "RESULT ";
    }

    // split first word
    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;

    if (cmd == "ADD") {
        long a=0, b=0;
        std::string rest = line.substr(4);
        if (!parseTwoInts(rest, a, b)) {
            return "RESULT ERR";
        }
        long result = a + b;
        return "RESULT " + std::to_string(result);
    }
    else if (cmd == "MUL") {
        long a=0, b=0;
        std::string rest = line.substr(4);
        if (!parseTwoInts(rest, a, b)) {
            return "RESULT ERR";
        }
        long result = a * b;
        return "RESULT " + std::to_string(result);
    }
    else if (cmd == "ECHO") {
        std::string rest = line.substr(5);
        return "RESULT " + rest;
    }

    return "RESULT UNKNOWN_CMD";
}

} // namespace server
