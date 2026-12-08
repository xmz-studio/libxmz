#include <libxmz/io.hpp>
#include <libxmz/log.hpp>
#include <string>

int main(int argc, char* argv[])
{
    (void)argc;
    xmz::println("hello I am", argv[0]);
    xmz::perrln("this is error msg");
    xmz::fprintln(xmz::fout, "this is a stdout msg from xmz::fprintln output");
    xmz::fprintln(xmz::ferr, "this is a stderr msg form xmz::fprintln output");
    xmz::perr("this is error msg");
    xmz::println();
    xmz::print("this is info msg");
    xmz::println();
    return 0;
}
