#include "test.h"

int test_checks, test_failures;

int main(void)
{
    test_canvas();

    printf("%d checks, %d failures\n", test_checks, test_failures);
    return test_failures != 0;
}
