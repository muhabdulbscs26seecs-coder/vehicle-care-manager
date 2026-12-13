# tests

Put small test programs here, one per module, e.g. `test_dates.cpp`, that call your
functions with known inputs and print PASS / FAIL. Write down every case (input,
expected result, actual result) in `docs/TEST_LOG.md`: Sir asks for testing evidence.

Compile one test, for example:

    g++ -std=c++17 -Iinclude tests/test_dates.cpp src/datetime_utils.cpp -o test_dates
