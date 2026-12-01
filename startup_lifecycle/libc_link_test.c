#include <stdio.h>
#include <string.h>
#include <stdlib.h>

volatile int test_result = 0;

int main(void)
{
    char buffer[32];
    const char *text = "AutoCore";

    (void)snprintf(buffer, sizeof(buffer), "%s-%d", text, 9);

    if (strcmp(buffer, "AutoCore-9") == 0 &&
        strlen(buffer) == 10U &&
        memchr(buffer, 'C', sizeof(buffer)) != NULL) {
        test_result = 1;
    }

    return 0;
}
