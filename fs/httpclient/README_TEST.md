# HttpClient Regression Test

This regression test demonstrates the usage of HttpClient for performing HTTP requests and validates its functionality.

## Description

The test executes two types of HTTP requests:

1. GET request to obtain information about the latest wallet version
2. POST request with JSON-RPC to execute the "version" method

The test is considered successful if at least one of the requests completes without errors.

## Building

To build the regression test, activate the `BUILD_HTTP_CLIENT_TEST` option during CMake configuration:

```bash
cmake -DBUILD_HTTP_CLIENT_TEST=ON ..
make
```

## Running

Tests can now be executed in three ways:

### 1. Automatic Execution After Full Build

Regression tests are automatically executed at the very end of the full project build. This ensures all tests run after all components have been successfully built.

### 2. Local Execution During Library Build

For automatic test execution right after building the library, you can use the `RUN_HTTP_CLIENT_TEST_ON_BUILD` option:

```bash
cmake -DBUILD_HTTP_CLIENT_TEST=ON -DRUN_HTTP_CLIENT_TEST_ON_BUILD=ON ..
make
```

### 3. Manual Execution

You can run the test manually by executing:

```bash
./cellframe-ui-sdk/cellframenode/httpclient/http_client_test
```

or using the special make target:

```bash
make run_http_client_test
```

## Current Project Settings

By default, the project is configured with:
- `BUILD_HTTP_CLIENT_TEST=ON` - test is built automatically
- `RUN_HTTP_CLIENT_TEST_ON_BUILD=OFF` - test does not run locally during library build
- Tests run globally at the end of the full project build

## Interpreting Results

The test outputs detailed information about executed requests and their results.

- "GET test result: PASSED" - GET request completed successfully
- "POST test result: PASSED" - POST request completed successfully
- "Overall test result: PASSED" - at least one of the tests completed successfully

## Notes

- A 3-second timeout is used for each request during testing
- Network errors are handled and output to the console
- HTTP requests use port 80 (not HTTPS) 