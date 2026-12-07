/* bobris 2026: C library header for the Neuros firmware (C54x: 16-bit
   char and int, 32-bit long). Written from the C standard; declares what
   the firmware and source/RTS use. Same licence as the rest of the firmware. */
#ifndef _MATH
#define _MATH

/* double is 32 bits on the C54x (same as float) */
#define HUGE_VAL 3.40282347e+38

double sin(double x);
double cos(double x);
double tan(double x);
double asin(double x);
double acos(double x);
double atan(double x);
double atan2(double y, double x);
double sinh(double x);
double cosh(double x);
double tanh(double x);
double exp(double x);
double log(double x);
double log10(double x);
double pow(double x, double y);
double sqrt(double x);
double fabs(double x);
double floor(double x);
double ceil(double x);
double fmod(double x, double y);
double frexp(double x, int *e);
double ldexp(double x, int e);
double modf(double x, double *ip);

#endif
