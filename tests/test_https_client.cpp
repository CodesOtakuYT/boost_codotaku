#include <gtest/gtest.h>
#include <boost_codotaku/https_client.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ssl/context.hpp>
#include <boost/json.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <iostream>

namespace asio = boost::asio;
namespace ssl = asio::ssl;
namespace urls = boost::urls;
namespace json = boost::json;

TEST(HttpsClientTest, GetJsonReturnsObject) {
    asio::io_context io;
    ssl::context ctx(ssl::context::tls_client);

    HttpsClient client(io.get_executor(), ctx, true);

    urls::url url("https://jsonplaceholder.typicode.com/todos/1");
    bool test_passed = false;

    asio::co_spawn(io.get_executor(),
                   [&client, url, &test_passed]() -> asio::awaitable<void> {
                       try {
                           // Use get_json to automatically parse JSON
                           json::value jv = co_await client.get_json<json::value>(url);

                           // Check that it’s an object and contains the "id" field
                           EXPECT_TRUE(jv.is_object());
                           EXPECT_TRUE(jv.as_object().contains("id"));
                           EXPECT_TRUE(jv.as_object().contains("title"));

                           test_passed = true;
                       } catch (const std::exception &e) {
                           std::cerr << "Coroutine exception: " << e.what() << std::endl;
                           test_passed = false;
                       } catch (...) {
                           std::cerr << "Coroutine unknown exception" << std::endl;
                           test_passed = false;
                       }
                       co_return;
                   },
                   asio::detached
    );

    io.run();
    EXPECT_TRUE(test_passed);
}
