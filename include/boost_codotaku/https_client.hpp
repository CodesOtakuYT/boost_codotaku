#pragma once
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast.hpp>
#include <boost/url.hpp>
#include <boost/json.hpp>

namespace asio = boost::asio;
namespace urls = boost::urls;
namespace beast = boost::beast;
namespace json = boost::json;

namespace ssl = asio::ssl;
namespace http = beast::http;
using tcp = asio::ip::tcp;

class HttpException final : public std::runtime_error {
public:
    http::status status_;
    std::string reason_;

    HttpException(http::status status, std::string reason);
};

class HttpsClient {
public:
    HttpsClient(asio::any_io_executor executor, ssl::context &ssl_context, bool skip_verify = false);

    void close();

    template<typename Body>
    asio::awaitable<http::response<Body> > get(const urls::url &url) {
        co_await ensure_connected(url.host());

        http::request<http::empty_body> request{http::verb::get, url.encoded_target(), 11};
        request.set(http::field::host, url.host());
        request.set(http::field::user_agent, "Beast");
        request.set(http::field::connection, "keep-alive");
        co_await http::async_write(stream_, request);

        beast::flat_buffer buffer;
        http::response<Body> response;
        co_await http::async_read(stream_, buffer, response);

        if (response.result() != http::status::ok) {
            close();
            throw HttpException(response.result(), response.reason());
        }

        co_return response;
    }

    template<typename T>
    asio::awaitable<T> get_json(const urls::url &url) {
        auto response = co_await get<http::string_body>(url);
        const auto json_value = json::parse(response.body());
        co_return json::value_to<T>(json_value);
    }

private:
    asio::awaitable<void> ensure_connected(const std::string &host);

    bool skip_verify_ = false;
    tcp::resolver resolver_;
    ssl::stream<tcp::socket> stream_;
    std::string connected_host_;
};
