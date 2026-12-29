ex age = 20;
loyal multiplier = 2;

ex result = (age + 5) * multiplier;

yap result;

if (age > 18) {
    yap "Adult";
} else {
    yap "Minor";
}

ex counter = 0;

while (counter < 3) {
    counter = counter + 1;
}