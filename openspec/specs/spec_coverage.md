# Openspec Coverage Report

**Total Score: 94.53 / 100**

---

## Code to Spec Coverage: 34.53 / 40
  - Reference Coverage:  17.63 / 20
    - Covered via spec 'Covered Code' sections: 245 method(s)
    - Additionally covered via '// Spec:' comments: 0 method(s)
  - Spec Existence:      10.00 / 10
  - Spec Completeness:   2.50 / 5  (1/2 specs have all required sections)
  - No Orphaned Code:    4.41 / 5

### Spec Completeness Detail
  - ✗ `openspec/specs/spec_coverage.md`: missing: overview, description, requirements
  - ✓ `openspec/specs/entservices-runtime/spec.md`: all required sections present

## Architecture HLA Specification: 10 / 10
  - Presence of HLA Spec:             3 / 3
  - Clarity of Architecture Diagrams: 3 / 3
  - Component/Module Mapping:         2 / 2
  - Traceability to Code:             2 / 2

## Performance Specification: 10 / 10
  - Presence of Performance Spec:  3 / 3
  - Defined Performance Metrics:   3 / 3
  - Test Coverage for Performance: 2 / 2
  - Results & Validation:          2 / 2

## External Interface Specification: 10 / 10
  - Presence of Interface Spec:  3 / 3
  - Defined Inputs/Outputs:      3 / 3
  - Documentation Completeness:  2 / 2
  - Validation/Examples:         2 / 2

## Security Specification: 10 / 10
  - Presence of Security Spec: 3 / 3
  - Threat Model/Analysis:     3 / 3
  - Security Requirements:     2 / 2
  - Validation/Testing:        2 / 2

## Versioning & Compatibility: 10 / 10
  - Presence of Versioning Spec:    3 / 3
  - Versioning Scheme Defined:      3 / 3
  - Backward/Forward Compatibility: 2 / 2
  - Migration/Upgrade Path:         2 / 2

## Conformance Testing Automation and Validation: 10 / 10
  - Presence of Conformance Tests: 3 / 3
  - Test Coverage:                 3 / 3
  - Test Documentation:            2 / 2
  - Validation Results:            2 / 2

---

## Orphaned Code Methods (not covered by any spec) — 33 total
- `WebKitBrowser/LoggingUtils.cpp`: `taskDir`
- `WebKitBrowser/WebKitImplementation.cpp`: `hangdetector`
- `WebKitBrowser/WebKitImplementation.cpp`: `webkit_web_view_get_web_process_identifier`
- `WebKitBrowser/WebKitImplementation.cpp`: `payloadStr`
- `WebKitBrowser/WebKitBrowser.cpp`: `result`
- `WebKitBrowser/WebKitBrowser.cpp`: `count`
- `WebKitBrowser/CookieJar.cpp`: `ss`
- `WebKitBrowser/InjectedBundle/BridgeObject.cpp`: `WKStringCreateWithUTF8CString`
- `WebKitBrowser/InjectedBundle/BridgeObject.cpp`: `JSValueMakeNull`
- `WebKitBrowser/InjectedBundle/BridgeObject.cpp`: `JSStringCreateWithUTF8CString`
- `WebKitBrowser/InjectedBundle/BridgeObject.cpp`: `function`
- `WebKitBrowser/InjectedBundle/BridgeObject.cpp`: `string`
- `WebKitBrowser/InjectedBundle/HawaiiMessage.cpp`: `JSValueMakeNull`
- `WebKitBrowser/InjectedBundle/NotifyWPEFramework.cpp`: `JSValueMakeNull`
- `WebKitBrowser/InjectedBundle/Milestone.cpp`: `JSValueMakeNull`
- `WebKitBrowser/Extension/BridgeObject.cpp`: `function`
- `WebKitBrowser/CookieJarCrypto/CookieJarCryptoExample.h`: `decryptor`
- `WebKitBrowser/CookieJarCrypto/CookieJarCryptoExample.h`: `encryptor`
- `WebKitBrowser/TimeZone/TimeZoneSupport.cpp`: `timeZone`
- `PerformanceMetrics/SyslogOutput.cpp`: `metrics`
- `PerformanceMetrics/SyslogOutput.cpp`: `eventName`
- `PerformanceMetrics/SyslogOutput.cpp`: `statmStream`
- `PerformanceMetrics/PerformanceMetrics.cpp`: `if`
- `BrowserLauncher/src/main.cpp`: `factory`
- `BrowserLauncher/src/main.cpp`: `g_strcmp0`
- `BrowserLauncher/src/launchconfig.cpp`: `ifs`
- `BrowserLauncher/src/launchconfig.cpp`: `std::quoted`
- `BrowserLauncher/src/wpewebkit/wpewebkitview.cpp`: `m_maxMemorySavingIterations`
- `BrowserLauncher/src/wpewebkit/wpewebkitconfig.cpp`: `escaped`
- `BrowserLauncher/src/wpewebkit/testing/extension/testrunnerextension.cpp`: `url`
- `BrowserLauncher/src/wpewebkit/testing/extension/testrunnerextension.cpp`: `jsc_value_new_null`
- `BrowserLauncher/src/wpewebkit/extensions/badger/transport.cpp`: `g_object_ref`
- `BrowserLauncher/tests/browserlauncher_test.cc`: `callback`
