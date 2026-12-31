#include <core>
#include <float>
native check(bool:cond, id);
native print_s(const s[]);
native take_any(any:v) = check;

new const Float:k[3][2] = { {0.0, 1.0}, {2.0, 3.5}, {4.0, 5.0} };
new b[3] = {10, 20, 30};
new s[] = "hello";
new names[2][8] = { "ab", "cde" };

main()
{
    check(b[0] == 10 && b[2] == 30, 1);
    check(sizeof b == 3, 2);
    check(s[0] == 'h' && s[4] == 'o' && s[5] == 0, 3);
    check(sizeof s == 6, 4);
    check(k[1][1] == 3.5, 5);
    check(names[1][2] == 'e', 6);
    new t[16] = "xyz";
    check(t[1] == 'y', 7);
    print_s("literal");
    check(bool:1, 8);
}
