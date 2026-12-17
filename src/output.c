#include <stdio.h>
#include <stdarg.h>

void output_printf(FILE *out, const char *format, ...)
{
	va_list args;

	va_start(args, format);
	vprintf(format, args);
	va_end(args);

	if (out != NULL)
	{
		va_start(args, format);
		vfprintf(out, format, args);
		va_end(args);
	}
}