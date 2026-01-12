#include <stdio.h> // 用于输出关键变量，方便验证结果
int main(int argc, char *argv[])
{
    int nWeigh, nMiles, nLong, nDiscount, Price[10], i, nFee;
    nWeigh = 10;
    nMiles = 5;
    nLong = 0;
    if (nMiles > 10)
        nLong = 1;
    if (nLong == 1 && nWeigh > 50)
        nDiscount = 4;
    else if (nLong == 1 && nWeigh > 40)
        nDiscount = 3;
    else if (nLong == 1 && nWeigh > 30)
        nDiscount = 2;
    else
        nDiscount = 1;
    for (i = 0; i < 10; i++)
        Price[i] = i * 20;
    i = 0;
    nFee = 0;
    while (i < nMiles && nFee < 100)
    {
        nFee = nFee + Price[i];
        i++;
    }
    switch (nDiscount)
    {
    case 1:
        nFee = nFee + 100;
        break;
    case 2:
        nFee = nFee + 80;
        break;
    case 3:
        nFee = nFee + 40;
    case 4:
        nFee = nFee + 10;
        break;
    default:
        nFee = 200;
    }
    // 新增：输出关键变量，验证逻辑
    printf("nDiscount=%d, nFee=%d\n", nDiscount, nFee);
    return 0;
}