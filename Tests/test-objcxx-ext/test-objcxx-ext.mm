// test-objcxx-ext.mm
#include <libxmz/objcxx-ext.hpp>

@interface ld_box : NSObject
- (long double)value;
@end
@implementation ld_box

- (long double)value
{
	return 3.14159265358979323846L;
}

@end

int main()
{
	ld_box *b = [ld_box new];
	long double v = xmz::objcxx::send_msg<long double>(b, @selector(value));
	NSLog(@"%Lf", v);
	return 0;
}
