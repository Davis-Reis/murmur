#include "framing.hpp"
#include "check.hpp"

#include <cassert>
#include <string_view>
#include <span>

int main() {

    using namespace std::literals;
    
    std::string IP = "127.0.0.1";
    constexpr std::uint16_t port = 0;

    // write testing
    void writeTests() { 
        auto listener = socpp::Socket::listen(port);
        auto sock = socpp::Socket::connect(IP, listener.local_port());
        auto client = listener.accept();


        auto str = "Hello, World!"sv;
        std::vector<std::uint8_t> buffer(str.begin(), str.end());
        murmur::write_framed(sock, buffer);

        auto got = murmur::read_framed(client);
        CHECK(got.has_value());
        CHECK(*got == buffer);

        sock.close();
        CHECK(!murmur::read_framed(client).has_value());
        return;
    }

    // Clean close
    void closeTest() {
        auto listener = socpp::Socket::listen(port);
        auto sock = socpp::Socket::connect(IP, listener.local_port());
        auto client = listener.accept();

        sock.close();
        auto result = murmur::read_framed(client);
        CHECK(!result.has_value());
        return;
    }

    // Header len missmatch
    // For malicious connections
    // Readfamed should only ever encounter bytes 8, 4, len, 4, len
    // if we force 2, 2, ... we should throw
    void headerlenTest() {
        auto listener = socpp::Socket::listen(port);
        auto sock = socpp::Socket::connect(IP, listener.local_port());
        auto client = listener.accept();

        std::array<uint8_t, 2> partial{0x00, 0x00};
        sock.write_all(partial.data(), partial.size());
        sock.close();

        bool threw = false;
        try { murmur::read_framed(client); }
        catch (const socpp:ConnectionError&) { threw = true };
        CHECK(threw);
        return;
    }

    void bodylenTest() {
        auto listener = socpp::Socket::listen(port);
        auto sock = socpp::Socket::connect(IP, listener.local_port());
        auto client = listener.accept();

        std::array<uint8_t, 4> header{0x00, 0x00, 0x00, 0x64};  // 0x64 in last position means len 100
        std::array<uint8_t, 10> body{};                         // only send 10
        
        sock.write_all(header.data(), header.size());
        sock.write_all(body.data(), body.size());
        sock.close();

        bool thew = false;
        try { murmur::read_framed(client); }
        catch (const socpp::ConnectionError&) { threw = true; }
        CHECK(threw);
        return;
    }

    writeTest();
    closeTest();
    headerlenTest();
    bodylenTest();

    return 0;
}
