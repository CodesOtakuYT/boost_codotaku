#include "../include/boost_codotaku/https_client.hpp"
#include <stdexcept>

HttpException::HttpException(http::status status, std::string reason)
    : std::runtime_error(
          std::format("HTTP {} ({})", static_cast<int>(status), reason)),
      status_(status),
      reason_(reason) {
}

TimeoutException::TimeoutException(const std::string &msg) : std::runtime_error(msg) {
}

HttpsClient::HttpsClient(asio::any_io_executor executor, ssl::context &ssl_context, const bool skip_verify)
    : skip_verify_(skip_verify), resolver_(executor), stream_(executor, ssl_context) {
}

void HttpsClient::close() {
    connected_host_.clear();

    beast::error_code ec;
    auto &socket = stream_.lowest_layer();

    socket.shutdown(tcp::socket::shutdown_both, ec);
    socket.close(ec);
}

asio::awaitable<void> HttpsClient::ensure_connected(const std::string &host) {
    if (connected_host_ == host)
        co_return;

    if (!connected_host_.empty())
        close();

    if (host.empty())
        throw std::invalid_argument("URL host is empty");

    auto endpoints = co_await resolver_.async_resolve(host, "https");

    co_await asio::async_connect(stream_.lowest_layer(), endpoints);

    SSL_set_tlsext_host_name(stream_.native_handle(), host.c_str());

    if (skip_verify_) {
        stream_.set_verify_mode(ssl::verify_none);
    } else {
        stream_.set_verify_mode(ssl::verify_peer);
        stream_.set_verify_callback(ssl::host_name_verification(host));
    }

    stream_.lowest_layer().set_option(tcp::no_delay(true));

    co_await stream_.async_handshake(ssl::stream_base::client);

    connected_host_ = host;
}
