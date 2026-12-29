ex total = 0;

for (ex i = 0; i < 10; i = i + 1) {
    if (i == 3) {
        continue;
    }

    if (i == 7) {
        break;
    }

    yap i;

    total = total + i;
}

yap total;