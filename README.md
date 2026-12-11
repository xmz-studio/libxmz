# libxmz

## Introduce
a c++ library with simple functions  
**using namespace xmz;** is not recommended  

## example use
```cc
#include <string>

#include <libxmz/io.hpp>
#include <libxmz/fs.hpp>
#include <libxmz/aux.hpp>

int main(void)
{
	std::string path = "./example";
	std::string file = path + "/example.txt";

	xmz::println("this is example program");

	if (xmz::aux::is_dir(path))
		xmz::println("dir:", path, "exist");
	else {
		if (xmz::fs::mkdir(path))
			xmz::println("dir:", path, "created");
		else {
			xmz::perrln("mkdir failed!");
			return 1;
		}
	}

	if (xmz::fs::writefile("hello world\n", file))
		xmz::println("write:", file, "ok");
	else {
		xmz::perrln("write failed!");
		return 1;
	}

	std::string text = xmz::fs::readfile_str(file);
	if (text.empty()) {
		xmz::perrln("read failed!");
		return 1;
	}
	xmz::println("read back:", text);
	return 0;
}
```

---

