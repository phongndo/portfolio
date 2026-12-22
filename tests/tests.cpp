// Checks the parts of the site that do not need a browser, as they compile.

#include "markup.hpp"
#include "sha256.hpp"

namespace {

using namespace portfolio;

static_assert(hex(sha256("")) ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
static_assert(hex(sha256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")) ==
              "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
static_assert(base64(sha256("abc")) == "ungWv48Bz+pBQUDeXa4iI7ADYaOWF3qctBD/YfIAFa0=");

static_assert(minify_html("<p>\n  a\n  <b>c</b>\n</p>\n<p>") == "<p>\na\n<b>c</b></p><p>");
static_assert(
    minify_css("/* x */\na b,\nc {\n  top: calc(1px + 2px);\n  content: \"; \" / \"\";\n}\n") ==
    "a b,c{top:calc(1px + 2px);content:\"; \" / \"\"}");

} // namespace

int main() {}
