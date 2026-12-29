ex x = 10;

{
    ex x = 20;
    yap x;
}

yap x;

ex i = 0;

while (i < 3) {
    if (i == 1) {
        yap 100;
    } else {
        yap i;
    }

    i = i + 1;
}