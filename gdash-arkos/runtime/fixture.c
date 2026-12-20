/* Exercise an unresolved guest-to-host import and guest constructors. */
extern int gd_test_add(int, int);
static int result;
__attribute__((constructor)) static void setup(void){result=gd_test_add(19,23);}
int gd_fixture_result(void){return result;}
