#include "../vkernel.h"

int main(void)
{
	char x = 0;

	char* output = (char*) SREG;

	*output = x;
	
	while (1) {}

	return 0;
}
