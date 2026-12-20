// Пример патча: этот код вливается в PROGRAM\GPK\NumberUtilities.c при запуске через загрузчик.
#define EXAMPLE_MOD_ON 1

void Example_Hello()
{
	trace("example mod: hello");
}
