#include <stdio.h>
#include <sqlite3.h>

int main(void)
{
    /* Get SQLite version as a string */
    const char *version_str = sqlite3_libversion();

    /* Get SQLite version as an integer */
    int version_num = sqlite3_libversion_number();

    /* Check if SQLite is threadsafe */
    int threadsafe = sqlite3_threadsafe();

    printf("SQLite version (string): %s\n", version_str);
    printf("SQLite version (number): %d\n", version_num);
    printf("SQLite threadsafe: %s\n", threadsafe ? "yes" : "no");

    return 0;
}