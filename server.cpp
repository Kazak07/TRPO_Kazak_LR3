#include "http.hpp"
#include <charconv>
#include <iostream>
#include <regex>
#include <string>

using namespace std;
using http::Request;
using http::Response;

// Умножаем (n - 1)! на n по цифрам, начиная с единиц.
string factorial(int n) {
    if (n == 0) return "1";
    string digits = factorial(n - 1);
    int carry = 0;
    for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
        int value = (*it - '0') * n + carry;
        *it = char('0' + value % 10);
        carry = value / 10;
    }
    if (carry != 0) digits = to_string(carry) + digits;
    return digits;
}

Response handle(const Request& req) {
    if (req.path == "/" || req.path == "/client.js") {
        if (req.method != "GET")
            return http::error(405, "Используйте GET.", "GET");
        if (req.path == "/")
            return http::file("index.html", "text/html");
        return http::file("client.js", "text/javascript");
    }

    if (req.path != "/api/v1/factorial")
        return http::error(404, "Путь не найден.");
    if (req.method != "POST")
        return http::error(405, "Используйте POST.", "POST");
    if (req.type != "application/json")
        return http::error(415, "Нужен тип application/json.");

    // Принимаем объект с единственным полем n и целым числом.
    static const regex form(
        R"([ \t\r\n]*\{[ \t\r\n]*"n"[ \t\r\n]*:[ \t\r\n]*)"
        R"((-?(?:0|[1-9][0-9]*))[ \t\r\n]*\}[ \t\r\n]*)");
    smatch match;
    if (!regex_match(req.body, match, form))
        return http::error(400, "Укажите одно поле n с целым числом.");

    string text = match[1].str();
    int n = 0;
    auto parsed = from_chars(text.data(), text.data() + text.size(), n);
    if (parsed.ec != errc{} || n < 0 || n > 1000)
        return http::error(400, "Введите целое число от 0 до 1000.");

    string answer = factorial(n);
    cout << n << "! = " << answer << endl;
    return {200, "{\"data\":{\"factorial\":\"" + answer + "\"}}"};
}

int main() {
    return http::serve(8080, handle);
}
