// test-ptr.mm
#import <Foundation/Foundation.h>
#include <libxmz/ptr.hpp>

int main()
{
	@autoreleasepool {
		NSString *s = [NSString stringWithFormat:@"hello %d", 42];
		auto h1 = xmz::ptr::make_shared_objc<xmz::ptr::ownership::retain>(s);

		NSString *s2 = [[NSString alloc] initWithUTF8String:"owned"];
		void *raw = xmz::ptr::adopt_from_arc(s2); // +1, ARC released
		auto h2 =
		    xmz::ptr::make_unique_objc_adopted_raw(xmz::ptr::adopted_raw{raw});

		NSArray *arr = @[ @"a", @"b" ];
		auto h3 = xmz::ptr::make_shared_objc<xmz::ptr::ownership::borrow>(arr);

		CFStringRef cf = CFStringCreateWithCString(
		    kCFAllocatorDefault, "cf", kCFStringEncodingUTF8);
		auto h4 = xmz::ptr::make_unique_cf<xmz::ptr::ownership::adopt>(cf);

		xmz::ptr::handle hh(std::move(h1));
		auto info =
		    xmz::ptr::describe(hh, "string", xmz::ptr::ownership::retain);
		NSLog(@"name=%s addr=%lu",
		      info.name.data(),
		      info.addr ? (unsigned long)*info.addr : 0UL);
	}
	return 0;
}
