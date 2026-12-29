/\ Inferred types /\
ex age = 20;
ex price = 19.5;
ex active = true;
ex name = "DAS";

/\ Explicit types /\
ex score: int = 100;
ex temperature: float = 36.5;
ex enabled: bool = true;
ex language: string = "DAS";

/\ Dynamic type /\
ex data: dynamic = 100;
data = "Hello";
data = true;

/\ String concatenation /\
ex greeting = "Hello " + "DAS";

/\ Arithmetic /\
ex result = (age + score) * 2;

/\ Comparisons /\
ex is_adult = age >= 18;

yap greeting;
yap result;
yap is_adult;