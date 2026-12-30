# entservices-runtime

## Purpose
Describe and validate the runtime behavior shared by the WebKitBrowser plugins, PerformanceMetrics plugin, and BrowserLauncher in this repository.

## Overview
This specification defines the runtime behavior of the `entservices-runtime` repository. It covers the repository's WebKit-based plugin implementations, performance metrics plugin, and standalone browser launcher.

The repository SHALL provide:
- WebKitBrowser and its optional application variants.
- PerformanceMetrics for observing and reporting plugin and browser lifecycle activity.
- BrowserLauncher for launching and controlling browser applications.

## Description
`entservices-runtime` is a CMake-based collection of runtime plugins and applications built for WPEFramework. WebKitBrowser loads web content and exposes browser, state, and JavaScript-facing behavior. PerformanceMetrics observes other plugins through callsigns or class names and emits lifecycle, state, URL, visibility, closure, load, and memory metrics. BrowserLauncher provides a separate native browser process and launch configuration.

The components interact as follows:

```text
+-------------------+       lifecycle/interface notifications
| PerformanceMetrics| <---------------------------------------+
+---------+---------+                                         |
          | observes by callsign or classname                  |
          v                                                    |
+-------------------+       browser/state interfaces        +---------+
| WebKitBrowser     | ------------------------------------> | Browser |
| and app variants  |                                      | runtime |
+---------+---------+                                      +---------+
          |
          | loads
          v
+-------------------+
| WPE WebKit page   |
+-------------------+

+-------------------+
| BrowserLauncher   | -> launches BrowserController -> WPE WebKit process
+-------------------+
```

## Requirements

### Requirement: Repository component selection
The build SHALL support independently selecting WebKitBrowser and PerformanceMetrics through CMake options. BrowserLauncher SHALL remain separately configurable and SHALL support test compilation through `ENABLE_TESTS`.

#### Scenario: WebKitBrowser is enabled
- **WHEN** `PLUGIN_WEBKITBROWSER` is enabled
- **THEN** the build SHALL add the WebKitBrowser subdirectory

#### Scenario: PerformanceMetrics is enabled
- **WHEN** `PLUGIN_PERFORMANCEMETRICS` is enabled
- **THEN** the build SHALL add the PerformanceMetrics subdirectory

### Requirement: WebKitBrowser plugin configuration
The WebKitBrowser plugin SHALL support execution mode, initial URL, user agent, transparency, resolution, media, JavaScript, storage, cookie, memory-pressure, and Web Inspector configuration.

#### Scenario: Plugin instance uses configured runtime settings
- **WHEN** WPEFramework initializes a WebKitBrowser instance
- **THEN** the implementation SHALL apply the instance configuration to the browser runtime

#### Scenario: Optional application variant is enabled
- **WHEN** an optional YouTube, Apps, UX, Resident App, Search and Discovery App, HTML App, Lightning App, or JSPP CMake option is enabled
- **THEN** the build SHALL configure and expose that application variant

### Requirement: Browser lifecycle notifications
The WebKitBrowser implementation SHALL expose browser lifecycle, state, URL, loading, visibility, closure, and page notification behavior to WPEFramework consumers.

#### Scenario: Browser implementation publishes lifecycle state
- **WHEN** the browser changes state or page status
- **THEN** registered WPEFramework notifications SHALL receive the corresponding update

### Requirement: Cookie and storage support
The WebKitBrowser plugin SHALL support persistent local storage, IndexedDB, cookie storage, and origin storage quotas. Cloud cookie import/export SHALL be available only when `PLUGIN_WEBKITBROWSER_CLOUD_COOKIEJAR` is enabled.

#### Scenario: Cloud cookie support is disabled
- **WHEN** `PLUGIN_WEBKITBROWSER_CLOUD_COOKIEJAR` is disabled
- **THEN** normal browser-cookie handling SHALL remain available
- **AND THEN** cloud cookie import/export SHALL not be enabled

### Requirement: Metrics observation target
PerformanceMetrics SHALL support exactly one observation target: a callsign or a class name.

#### Scenario: Callsign target is configured
- **WHEN** only a non-empty observable callsign is configured
- **THEN** PerformanceMetrics SHALL observe matching plugin instances

#### Scenario: Class-name target is configured
- **WHEN** only a non-empty observable class name is configured
- **THEN** PerformanceMetrics SHALL observe matching plugin class instances

#### Scenario: Observation target configuration is invalid
- **WHEN** neither target is configured or both targets are configured
- **THEN** initialization SHALL return a diagnostic and SHALL not create observers

### Requirement: Metrics lifecycle observation
PerformanceMetrics SHALL register plugin activation and deactivation notifications and cleanly release observers.

#### Scenario: Target plugin activates
- **WHEN** a configured target plugin activates
- **THEN** PerformanceMetrics SHALL create and enable the appropriate observable

#### Scenario: Target plugin deactivates
- **WHEN** a configured target plugin deactivates
- **THEN** PerformanceMetrics SHALL deactivate and release the observer

#### Scenario: Metrics plugin deinitializes
- **WHEN** PerformanceMetrics deinitializes
- **THEN** it SHALL unregister framework notifications and deinitialize every remaining observer

### Requirement: Metrics interface adaptation
PerformanceMetrics SHALL adapt its observable to the interfaces supported by the target plugin.

#### Scenario: Target supports IWebBrowser
- **WHEN** the target exposes `Exchange::IWebBrowser`
- **THEN** PerformanceMetrics SHALL observe web-browser loads and failures

#### Scenario: Target supports IBrowser
- **WHEN** the target does not expose `IWebBrowser` but exposes `Exchange::IBrowser`
- **THEN** PerformanceMetrics SHALL observe browser URL, visibility, load, and closure events

#### Scenario: Target supports state control
- **WHEN** the target does not expose browser interfaces but exposes `IStateControl`
- **THEN** PerformanceMetrics SHALL observe resumed and suspended state changes

#### Scenario: Target supports only basic plugin lifecycle
- **WHEN** the target exposes none of the specialized interfaces
- **THEN** PerformanceMetrics SHALL emit basic activation and deactivation metrics

### Requirement: Metrics output implementation
PerformanceMetrics SHALL support tracing and syslog logger implementations selected by CMake.

#### Scenario: Tracing logger is selected
- **WHEN** `PLUGIN_PERFORMANCEMETRICS_LOGGER_IMPLEMENTATION` is `TRACING`
- **THEN** the tracing metrics implementation SHALL be built

#### Scenario: Unsupported logger is selected
- **WHEN** the configured logger implementation is neither `TRACING` nor `SYSLOG`
- **THEN** CMake SHALL stop with a clear error

### Requirement: BrowserLauncher launch configuration
BrowserLauncher SHALL parse command-line options and configuration overrides before constructing the launch configuration.

#### Scenario: Launch configuration is valid
- **WHEN** command-line options and configuration overrides resolve to valid values
- **THEN** BrowserLauncher SHALL construct the launch configuration and proceed

#### Scenario: Launch configuration is invalid
- **WHEN** malformed intent or configuration data is supplied
- **THEN** BrowserLauncher SHALL not start an invalid browser session

### Requirement: BrowserLauncher lifecycle and backend
BrowserLauncher SHALL expose lifecycle state and browser controller interfaces and SHALL support WPE WebKit as a backend.

#### Scenario: Browser lifecycle changes
- **WHEN** the browser or page lifecycle changes
- **THEN** BrowserLauncher SHALL update and expose the corresponding lifecycle state

#### Scenario: WPE WebKit backend is launched
- **WHEN** the launch configuration selects WPE WebKit
- **THEN** BrowserLauncher SHALL create the configured WPE WebKit browser backend

## Architecture / Design

### Components
- `WebKitBrowser/WebKitBrowser.cpp`: WPEFramework plugin wrapper.
- `WebKitBrowser/WebKitImplementation.cpp`: browser implementation and runtime behavior.
- `WebKitBrowser/WebKitBrowserJsonRpc.cpp`: JSON-RPC browser interface implementation.
- `WebKitBrowser/CookieJar.cpp`: browser cookie storage.
- `WebKitBrowser/Extension/`: out-of-process WebKit extension components.
- `WebKitBrowser/InjectedBundle/`: injected-bundle components for page integration.
- `WebKitBrowser/TimeZone/`: timezone support.
- `WebKitBrowser/LoggingUtils.cpp`: redirects process logs to a service (`RedirectAllLogsToService`).
- `WebKitBrowser/CookieJarCrypto/`: example encryption and decryption of the cookie jar payload.
- `WebKitBrowser/Extension/` components: `AAMPJSBindings` (AAMP JavaScript bindings), `BridgeObject` (page/plugin message bridge), `Milestone`, `NotifyWPEFramework`, `ProcessInfo`, `RequestHeaders`, `SecurityAgent` (Thunder security token for pages), `WhiteListedOriginDomainsList` (origin whitelist applied to WebKit).
- `WebKitBrowser/InjectedBundle/` components: the same bridge, header, whitelist and AAMP concerns for the injected-bundle build, plus `HawaiiMessage`, `ClassDefinition`, `JavaScriptFunction` and `Utils` helpers.
- `helpers/UtilsTelemetry.h`: telemetry helper used by the syslog metrics logger.
- `PerformanceMetrics/PerformanceMetrics.cpp`: plugin lifecycle and observer management.
- `PerformanceMetrics/PerformanceMetrics.h`: metrics interfaces and observable implementations.
- `PerformanceMetrics/TraceOutput.cpp`: tracing logger implementation.
- `PerformanceMetrics/SyslogOutput.cpp`: syslog logger implementation.
- `BrowserLauncher/src/browsercontroller.cpp`: browser process and lifecycle controller.
- `BrowserLauncher/src/launchconfig.cpp`: command-line and configuration handling.
- `BrowserLauncher/src/wpewebkit/wpewebkitbrowser.cpp`: WPE WebKit backend implementation.
- `BrowserLauncher/src/wpewebkit/wpewebkitview.cpp`: WPE web view creation, URL loading, page lifecycle state and memory saving (`WpePageLifecycleDelegate`).
- `BrowserLauncher/src/wpewebkit/wpewebkitconfig.cpp`: translation of launch configuration into WebKit settings, environment, user agent and cookie policy.
- `BrowserLauncher/src/wpewebkit/wpewebkitutils.cpp`: WebKit version detection.
- `BrowserLauncher/src/wpewebkit/extensions/`: Badger, logging, window, and test extensions.
- `BrowserLauncher/src/wpewebkit/extensions/badger/`: Badger extension with a WebSocket transport (`transport.cpp`) and client (`wsclient.cpp`).
- `BrowserLauncher/src/wpewebkit/testing/`: test runner and Westeros focus manager used by the launcher tests.

### Component Interaction
WebKitBrowser variants are generated from shared CMake configuration and implementation code. PerformanceMetrics discovers a target plugin through WPEFramework interfaces and adapts observation behavior according to the interfaces available on that plugin. BrowserLauncher remains a standalone executable project that uses launch configuration and browser controller abstractions to construct and control a WPE WebKit browser.

## External Interfaces
- WPEFramework plugin `IPlugin` lifecycle: `Initialize`, `Deinitialize`, and `Information`.
- WPEFramework plugin activation/deactivation notifications.
- Exchange browser interfaces, including `IBrowser` and `IWebBrowser` notifications.
- WPEFramework `IStateControl` resumed/suspended notifications.
- BrowserLauncher C++ interfaces:
  - `BrowserInterface`
  - `BrowserController`
  - `LaunchConfigInterface`
- BrowserLauncher command-line and configuration options documented in `BrowserLauncher/docs/options.md`.
- WebKitInspector over a configured host and port.
- JSON-RPC browser controls in `WebKitBrowserJsonRpc.cpp`.

### Interface inputs and outputs
- `IPlugin::Initialize(PluginHost::IShell* service)` takes the plugin service and returns a string: empty on success, an error message on failure.
- `IPlugin::Deinitialize(PluginHost::IShell* service)` takes the plugin service and returns nothing.
- `IPlugin::Information() const` returns a string.
- PerformanceMetrics configuration input has two string fields, `callsign` and `classname`; exactly one must be set. Output is a metrics record written through the selected logger.
- WebKitBrowser JSON-RPC:
  - Properties: `state` (get/set), `languages` (array of strings), `headers` (array of header data), `cookiejar` (get/set).
  - Method: `delete`, which takes a `path` and returns `ERROR_NONE` on success or `ERROR_GENERAL` on failure.
  - Events: `statechange` (parameter `suspended`, boolean) and `bridgequery` (parameter `message`, string), plus the browser events `loadfinished`, `loadfailed`, `urlchange`, `visibilitychange` and `pageclosure`.
- BrowserLauncher inputs are `--config=<file>` (default `/package/rdk.config`), `--url=<url>` (default `file:///package/index.html`), the `FIREBOLT_ENDPOINT` environment variable, and the `configuration.options` and `configuration.envs` entries described in `BrowserLauncher/docs/options.md`. Outputs are lifecycle state changes, page loading, and process exit.

### Usage examples
PerformanceMetrics configuration observing a callsign (from `PerformanceMetrics/PerfMetricsWebKitBrowser.config`):

```text
map()
    kv(callsign "WebKitBrowser")
end()
ans(configuration)
```

BrowserLauncher configuration (from `BrowserLauncher/docs/options.md`):

```json
{
  "configuration": {
    "options": [
      { "key": "cookieAcceptPolicy", "value": "no-third-party" },
      { "key": "localStorageQuotaBytes", "value": "-1" }
    ]
  }
}
```

BrowserLauncher build (from `BrowserLauncher/README.md`):

```bash
cmake -G 'Ninja' -DCMAKE_MAKE_PROGRAM=ninja -DCMAKE_TOOLCHAIN_FILE=<path to>/toolchain.cmake -DCMAKE_INSTALL_PREFIX:PATH=/runtime ..
```

## Performance
- Browser process resolution and media behavior SHALL be configurable without changing source code.
- Memory-pressure limits SHALL be configurable separately for WebKit web, GPU, network, and service-worker processes.
- Media segment buffer sizes SHALL be configurable through CMake or plugin configuration.
- PerformanceMetrics uptime and load counters SHALL avoid resetting counters on each notification; counters SHALL represent the active observation interval.
- BrowserLauncher SHALL validate and normalize storage quota values without starting a browser on invalid configuration.

### Performance metrics and measurement
- The syslog logger (`PerformanceMetrics/SyslogOutput.cpp`) measures launch and load metrics: URL load time in milliseconds, total, free and swapped memory, system uptime, CPU load averages (1, 5 and 15 minutes), and process resident set size read from `/proc`.
- The syslog logger reports these metrics as a JSON record through syslog and sends them as telemetry events named `LaunchMetrics_accum` and `BrowserDeactivation_accum`.
- BrowserLauncher monitors web process responsiveness (`WpeWebKitBrowser::checkBrowserResponsiveness`, hang timer) and reduces memory use for suspended pages (`WpePageLifecycleDelegate::enableMemorySaving`).
- Testing and validation: there is no automated performance test or benchmark in the repository. Results are observed from the emitted metrics, and no numeric target or goal is defined (see Open Queries).

## Security
- Web Inspector endpoints SHALL only be enabled or exposed according to configured addresses and deployment policy.
- Cookie storage and cloud cookie import/export SHALL process storage through the configured persistent storage paths.
- Local storage, IndexedDB, and origin storage SHALL use configured persistent paths and storage-ratio limits.
- BrowserLauncher SHALL reject malformed intents and launch failures according to the configured load-failure policy.
- Logging SHALL not require elevated privileges in application code.
- External browser pages SHALL not implicitly receive privileges beyond the WPEFramework and WebKit interfaces implemented by the plugin.

### Threat model and mitigations
- Threat: path traversal through the JSON-RPC `delete` method could remove files outside the plugin's persistent storage. Mitigation: `WebKitBrowser::DeleteDir` normalizes the path (resolving `..`) and `IsInsideStorage` refuses to delete anything outside `_persistentStoragePath`, logging an error and returning `ERROR_GENERAL`.
- Risk: the `SecurityAgent` extension exposes a Thunder security token to page JavaScript through a `token` function. Pages that can call it are trusted with that token, so only trusted content should be loaded in such an instance.
- Risk: cross-origin access is controlled by `WhiteListedOriginDomainsList`, which applies a configured origin whitelist to WebKit.
- Risk: the Web Inspector address defaults to `0.0.0.0:9224` (`PLUGIN_WEBKITBROWSER_WEBINSPECTOR_ADDRESS`), which listens on all interfaces unless a deployment overrides it.
- Risk: BrowserLauncher defaults `allowMixedContent` and `allowFileURLsCrossAccess` to `true` and offers `disableWebSecurity`, which `BrowserLauncher/docs/options.md` says to use only for trusted applications. Third-party cookies are rejected by default (`cookieAcceptPolicy` = `no-third-party`).
- Validation: `MalformedIntentTest::BrowserSurvivesMalformedInitialIntent` verifies that BrowserLauncher survives a malformed initial intent. No other security test, scan or audit exists in the repository (see Open Queries).

## Versioning & Compatibility
- PerformanceMetrics SHALL maintain its plugin metadata version as declared in implementation code.
- CMake options SHALL preserve existing defaults unless explicitly changed.
- Existing WebKitBrowser plugin callsigns and configurations SHALL remain compatible with the current configuration names.
- Optional app variants SHALL be disabled by default unless their CMake option is enabled.
- BrowserLauncher SHALL maintain the `0.2` project version and SHALL preserve the documented launch options.
- Interface and C++ ABI changes SHALL require corresponding CMake and implementation updates.

### Versioning scheme and upgrade path
- WebKitBrowser registers with the framework using `API_VERSION_NUMBER_MAJOR`, `API_VERSION_NUMBER_MINOR` and `API_VERSION_NUMBER_PATCH` (`SERVICE_REGISTRATION` in `WebKitBrowser.cpp`).
- PerformanceMetrics declares plugin version 1.0.0 (`Metadata<PerformanceMetrics>` in `PerformanceMetrics.cpp`) and `project_version(1.0.0)` in its CMake file.
- Repository releases use major.minor.patch tags (for example `1.2.6`) recorded in the root `CHANGELOG.md`, which `auto-changelog` generates.
- `WebKitBrowser/CHANGELOG.md` and `PerformanceMetrics/CHANGELOG.md` require an entry for each version change, labelled Added, Changed, Deprecated, Removed, Fixed or Security.
- The `update-changelog-and-api-version` workflow fails a pull request to `main` or `release/**` when `CHANGELOG.md` was not modified. This is the upgrade and change-tracking path for consumers.

## Conformance Testing & Validation
- BrowserLauncher tests SHALL cover browser lifecycle behavior, malformed intents, media capabilities, and page lifecycle behavior.
- PerformanceMetrics behavior SHALL be validated for callsign selection, class-name selection, invalid configuration, activation, deactivation, state changes, browser loads, visibility, and closure.
- WebKitBrowser builds SHALL validate default and optional variant configurations.
- The test suite SHALL cover cookie and storage configuration where the target environment provides the required dependencies.
- CMake validation SHALL fail clearly when a required logging implementation or framework dependency is unavailable.
- Automated test commands SHALL include the repository's existing CMake and test targets:
  - `cmake -DENABLE_TESTS=ON`
  - the BrowserLauncher test target

### Running and interpreting the tests
- Configure BrowserLauncher with `-DENABLE_TESTS=ON`, build, and run the `browser_launcher_tests` executable (defined in `BrowserLauncher/tests/CMakeLists.txt`). It is a GoogleTest binary, so a run reports each test as passed, failed or skipped, and a non-zero exit code means at least one test failed.
- The suites are `LifecycleStateTest`, `MalformedIntentTest`, `HdrSupportTest` and `DecodingInfoTest`. Some lifecycle cases call `GTEST_SKIP()` and are reported as skipped.
- The tests need GLib, GoogleTest, nlohmann_json and LibSoup 3.0, and use the Westeros compositor when it is found.
- Test results are tracked only by running the suite; no CI workflow in `.github/workflows/` runs it (see Open Queries).

## Covered Code
- CMakeLists.txt:
    - (build-level plugin selection: `PLUGIN_WEBKITBROWSER`, `PLUGIN_PERFORMANCEMETRICS`)
- WebKitBrowser/CMakeLists.txt:
    - (build-level WebKitBrowser options and application variants)
- WebKitBrowser/WebKitBrowser.cpp:
    - WebKitBrowser::Initialize
    - WebKitBrowser::Deinitialize
    - WebKitBrowser::Information
    - WebKitBrowser::Inbound
    - WebKitBrowser::Process
    - WebKitBrowser::DeleteDir
    - WebKitBrowser::LoadFinished
    - WebKitBrowser::LoadFailed
    - WebKitBrowser::URLChange
    - WebKitBrowser::VisibilityChange
    - WebKitBrowser::PageClosure
    - WebKitBrowser::BridgeQuery
    - WebKitBrowser::CookieJarChanged
    - WebKitBrowser::StateChange
    - WebKitBrowser::Deactivated
- WebKitBrowser/WebKitBrowser.h:
    - WebKitBrowser::DeleteDir
    - WebKitBrowser::LoadFinished
    - WebKitBrowser::LoadFailed
    - WebKitBrowser::URLChange
    - WebKitBrowser::VisibilityChange
    - WebKitBrowser::PageClosure
    - WebKitBrowser::BridgeQuery
    - WebKitBrowser::CookieJarChanged
    - WebKitBrowser::StateChange
    - WebKitBrowser::Deactivated
    - WebKitBrowser::RegisterAll
    - WebKitBrowser::UnregisterAll
    - WebKitBrowser::endpoint_delete
    - WebKitBrowser::get_state
    - WebKitBrowser::set_state
    - WebKitBrowser::get_languages
    - WebKitBrowser::set_languages
    - WebKitBrowser::get_headers
    - WebKitBrowser::set_headers
    - WebKitBrowser::get_cookiejar
    - WebKitBrowser::set_cookiejar
    - WebKitBrowser::event_statechange
    - WebKitBrowser::event_bridgequery
- WebKitBrowser/WebKitBrowserJsonRpc.cpp:
    - WebKitBrowser::RegisterAll
    - WebKitBrowser::UnregisterAll
    - WebKitBrowser::event_statechange
    - WebKitBrowser::event_bridgequery
- WebKitBrowser/WebKitImplementation.cpp:
    - WebKitImplementation::Configure
    - WebKitImplementation::Register
    - WebKitImplementation::Unregister
    - WebKitImplementation::SetURL
    - WebKitImplementation::GetURL
    - WebKitImplementation::Visibility
    - WebKitImplementation::Hide
    - WebKitImplementation::Show
    - WebKitImplementation::Suspend
    - WebKitImplementation::Resume
    - WebKitImplementation::DeactivateBrowser
    - WebKitImplementation::GetWebGetProcessIdentifier
    - WebKitImplementation::cookieManagerChangedCallback
- WebKitBrowser/CookieJar.cpp:
    - CookieJar::SetCookies
    - CookieJar::GetCookies
- WebKitBrowser/CookieJar.h:
    - CookieJar::Pack
    - CookieJar::Unpack
    - CookieJar::GetCookies
    - CookieJar::SetCookies
    - CookieJar::MarkAsStale
    - CookieJar::IsStale
    - CookieJar::WaitForRefresh
- WebKitBrowser/LoggingUtils.h:
    - RedirectAllLogsToService
- WebKitBrowser/TimeZone/TimeZoneSupport.h:
    - TimeZoneSupport::Initialize
    - TimeZoneSupport::Deinitialize
    - TimeZoneSupport::HandleTimeZoneFileUpdate
- WebKitBrowser/Extension/AAMPJSBindings.cpp:
    - LoadJSBindings
    - UnloadJSBindings
    - CanInjectJSBindings
    - aamp_LoadJSController
    - aamp_UnloadJSController
    - aamp_SetPageHttpHeaders
    - jscContextGetJSContext
- WebKitBrowser/Extension/AAMPJSBindings.h:
    - LoadJSBindings
    - UnloadJSBindings
    - SetHttpHeaders
- WebKitBrowser/Extension/BridgeObject.h:
    - HandleMessageToPage
    - InjectJS
- WebKitBrowser/Extension/Milestone.h:
    - InjectJS
- WebKitBrowser/Extension/NotifyWPEFramework.h:
    - InjectJS
- WebKitBrowser/Extension/ProcessInfo.h:
    - SetProcessName
- WebKitBrowser/Extension/RequestHeaders.h:
    - ApplyRequestHeaders
    - RemoveRequestHeaders
    - SetRequestHeaders
- WebKitBrowser/Extension/SecurityAgent.h:
    - InjectJS
- WebKitBrowser/Extension/WhiteListedOriginDomainsList.h:
    - Parse
    - AddWhiteListToWebKit
- WebKitBrowser/InjectedBundle/AAMPJSBindings.cpp:
    - LoadJSBindings
    - UnloadJSBindings
    - CanInjectJSBindings
    - aamp_LoadJSController
    - aamp_UnloadJSController
    - aamp_SetPageHttpHeaders
- WebKitBrowser/InjectedBundle/AAMPJSBindings.h:
    - LoadJSBindings
    - UnloadJSBindings
    - SetHttpHeaders
- WebKitBrowser/InjectedBundle/BridgeObject.h:
    - HandleMessageToPage
    - InjectJS
- WebKitBrowser/InjectedBundle/ClassDefinition.h:
    - Add
    - Remove
- WebKitBrowser/InjectedBundle/HawaiiMessage.cpp:
    - RegisterMessageListener
    - SendMessage
    - amazon_player_deinitialize
- WebKitBrowser/InjectedBundle/JavaScriptFunction.h:
    - BuildJSStaticFunction
    - ~JavaScriptFunction
- WebKitBrowser/InjectedBundle/RequestHeaders.h:
    - ApplyRequestHeaders
    - RemoveRequestHeaders
    - SetRequestHeaders
- WebKitBrowser/InjectedBundle/Utils.cpp:
    - WKStringToString
- WebKitBrowser/InjectedBundle/Utils.h:
    - WKStringToString
    - ConvertWKArrayToStringVector
    - AppendStringToWKArray
    - GetStringFromWKArray
    - GetBundle
    - GetURL
- WebKitBrowser/InjectedBundle/WhiteListedOriginDomainsList.h:
    - AddWhiteListToWebKit
    - RequestFromWPEFramework
- WebKitBrowser/InjectedBundle/main.cpp:
    - GetBundle
    - GetURL
- WebKitBrowser/TimeZone/TimeZoneSupport.cpp:
    - TimeZoneSupport::TimeZoneSupport
    - TimeZoneSupport::Initialize
    - TimeZoneSupport::Deinitialize
    - TimeZoneSupport::HandleTimeZoneFileUpdate
    - trim
- PerformanceMetrics/CMakeLists.txt:
    - (logger implementation selection, per-plugin config generation)
- PerformanceMetrics/PerformanceMetrics.cpp:
    - PerformanceMetrics::Initialize
    - PerformanceMetrics::Deinitialize
    - PerformanceMetrics::Information
    - PerformanceMetrics::PluginActivated
    - PerformanceMetrics::PluginDeactivated
    - PerformanceMetrics::CallsignPerfMetricsHandler::CreateObservable
- PerformanceMetrics/PerformanceMetrics.h:
    - PerformanceMetrics::CallsignPerfMetricsHandler
    - PerformanceMetrics::ClassnamePerfMetricsHandler
    - PerformanceMetrics::BasicObservable
    - PerformanceMetrics::StateObservable
    - PerformanceMetrics::BrowserObservable
    - PerformanceMetrics::WebBrowserObservable
    - PerformanceMetrics::Initialize
    - PerformanceMetrics::Deinitialize
    - PerformanceMetrics::Information
    - PerformanceMetrics::PluginActivated
    - PerformanceMetrics::PluginDeactivated
    - PerformanceMetrics::CreateObservable
    - PerformanceMetrics::LoggerFactory
- PerformanceMetrics/TraceOutput.cpp:
    - MetricsTraceOuput
    - MetricsTraceOuputBrowser
    - PerformanceMetrics::LoggerFactory
- PerformanceMetrics/SyslogOutput.cpp:
    - PerformanceMetrics::LoggerFactory
    - URLLoadedMetrics::Total
    - URLLoadedMetrics::Free
    - URLLoadedMetrics::Swapped
    - URLLoadedMetrics::Uptime
    - URLLoadedMetrics::RSSMemProcess
    - URLLoadedMetrics::StatmLine
    - URLLoadedMetrics::StartLoad
    - URLLoadedMetrics::IdleTime
    - URLLoadedMetrics::IsColdLaunch
    - URLLoadedMetrics::SetColdLaunch
    - getHostName
- BrowserLauncher/CMakeLists.txt:
    - (launcher project configuration, `ENABLE_TESTS`)
- BrowserLauncher/src/main.cpp:
    - main
    - parseRDKConfigOption
    - preLoadWPE
    - preLoadLib
- BrowserLauncher/src/launchconfig.h:
    - LaunchConfig::LaunchConfig
    - LaunchConfig::estimateLocalStorageQuota
    - LaunchConfig::printConfig
    - LaunchConfig::applyCmdLineOptions
    - LaunchConfig::applyOption
    - LaunchConfig::applyConfigOverrides
    - LaunchConfig::normalizeQuotas
- BrowserLauncher/src/launchconfig.cpp:
    - LocalFilePath
    - LaunchConfig::LaunchConfig
    - LaunchConfig::estimateLocalStorageQuota
    - LaunchConfig::printConfig
    - LaunchConfig::applyCmdLineOptions
    - LaunchConfig::applyOption
    - LaunchConfig::applyConfigOverrides
    - LaunchConfig::normalizeQuotas
- BrowserLauncher/src/browsercontroller.cpp:
    - BrowserController::launch
    - BrowserController::close
    - BrowserController::onBrowserLaunched
    - BrowserController::onFireboltConnected
    - BrowserController::onBrowserClose
    - BrowserController::onLifecycleStateChanged
    - BrowserController::onFocusedChanged
    - BrowserController::onHdrFormatChanged
    - BrowserController::onIntent
- BrowserLauncher/src/browsercontroller.h:
    - BrowserController::launch
    - BrowserController::close
    - BrowserController::onBrowserLaunched
    - BrowserController::onFireboltConnected
    - BrowserController::onBrowserClose
    - BrowserController::onLifecycleStateChanged
    - BrowserController::onFocusedChanged
    - BrowserController::onHdrFormatChanged
    - BrowserController::onIntent
- BrowserLauncher/src/wpewebkit/wpewebkitbrowser.h:
    - WpeWebKitBrowser::close
    - WpeWebKitBrowser::onBrowserClose
    - WpeWebKitBrowser::onBrowserCrashed
    - WpeWebKitBrowser::onBrowserUnresponsive
    - WpeWebKitBrowser::checkBrowserResponsiveness
    - WpeWebKitBrowser::startHangTimer
    - WpeWebKitBrowser::stopHangTimer
- BrowserLauncher/src/wpewebkit/wpewebkitbrowser.cpp:
    - WpeWebKitBrowser::WpeWebKitBrowser
    - WpeWebKitBrowser::startHangTimer
    - WpeWebKitBrowser::stopHangTimer
    - WpeWebKitBrowser::launch
    - WpeWebKitBrowser::navigateTo
    - WpeWebKitBrowser::setState
    - WpeWebKitBrowser::setScreenSupportsHDR
    - WpeWebKitBrowser::close
    - WpeWebKitBrowser::onBrowserClose
    - WpeWebKitBrowser::onBrowserCrashed
    - WpeWebKitBrowser::onBrowserUnresponsive
    - WpeWebKitBrowser::checkBrowserResponsiveness
    - WpeWebKitBrowser::dispose
- BrowserLauncher/src/wpewebkit/wpewebkitconfig.h:
    - WpeWebKitConfig::WpeWebKitConfig
    - WpeWebKitConfig::initExtensionDir
    - WpeWebKitConfig::getCpusAllowed
    - WpeWebKitConfig::setGStreamerEnvironment
    - WpeWebKitConfig::setRialtoEnvironment
    - WpeWebKitConfig::setEnvironment
    - WpeWebKitConfig::escapeJavascriptString
    - WpeWebKitConfig::userScripts
    - WpeWebKitConfig::userStyleSheets
    - WpeWebKitConfig::userAgent
    - WpeWebKitConfig::cookieAcceptPolicy
    - WpeWebKitConfig::extensionsDirectory
    - WpeWebKitConfig::commonExtensionSettings
    - WpeWebKitConfig::loadFailureErrorPage
- BrowserLauncher/src/wpewebkit/wpewebkitutils.h:
    - WpeWebKitUtils::webkitVersion
- BrowserLauncher/src/wpewebkit/wpewebkitconfig.cpp:
    - WpeWebKitConfig::setEnvironment
    - WpeWebKitConfig::webKitSettings
    - WpeWebKitConfig::userAgent
    - WpeWebKitConfig::cookieAcceptPolicy
    - WpeWebKitConfig::loadFailureErrorPage
- BrowserLauncher/src/wpewebkit/wpewebkitview.cpp:
    - WpeWebKitView::createView
    - WpeWebKitView::loadUrl
    - WpeWebKitView::setState
    - WpeWebKitView::tryClose
    - WpePageLifecycleDelegate::changeState
    - WpePageLifecycleDelegate::enableMemorySaving
    - WpePageLifecycleDelegate::disableMemorySaving
    - WpePageLifecycleDelegate::onMemorySavingTimerTimeout
    - currentState
- BrowserLauncher/src/wpewebkit/wpewebkitview.h:
    - WpeWebKitView::closeCallback
    - WpeWebKitView::configureUserContent
    - WpeWebKitView::getWebProcessIdentifier
    - WpeWebKitView::loadUrl
    - WpeWebKitView::onMemorySavingTimerTimeout
    - WpeWebKitView::runJavaScript
    - WpeWebKitView::setScreenSupportsHDR
    - WpeWebKitView::setState
    - WpeWebKitView::tryClose
- BrowserLauncher/src/wpewebkit/extensions/badger/transport.cpp:
    - WebSocketTransport
- BrowserLauncher/src/wpewebkit/extensions/badger/transport.h:
    - clear_transport
- BrowserLauncher/src/wpewebkit/extensions/badger/wsclient.cpp:
    - WsClient::connect
    - WsClient::connectInternal
    - WsClient::disconnect
    - WsClient::handleClosed
    - WsClient::handleConnectFinished
    - WsClient::handleMessage
    - WsClient::onWsClosed
    - WsClient::send
- BrowserLauncher/src/wpewebkit/extensions/badger/wsclient.h:
    - WsClient::connect
    - WsClient::connectInternal
    - WsClient::disconnect
    - WsClient::handleClosed
    - WsClient::handleConnectFinished
    - WsClient::handleMessage
    - WsClient::onWsClosed
    - WsClient::send
- BrowserLauncher/src/wpewebkit/testing/testrunner.cpp:
    - TestRunner::Create
    - TestRunnerImpl::EnsureInitialized
    - TestRunnerImpl::createSubView
    - TestRunnerImpl::handleDestroyTestCase
    - TestRunnerImpl::handleRunTestCase
    - TestRunnerImpl::handleTestCaseEnded
    - TestRunnerImpl::handleUserMessage
    - TestRunnerImpl::sendTestCaseResponse
    - TestRunnerImpl::setParentVisibility
    - EnsureInitialized
    - createSubView
    - endsWith
    - handleDestroyTestCase
    - handleRunTestCase
    - handleTestCaseEnded
    - prepareExtensionsDir
    - sendTestCaseResponse
    - setParentVisibility
- BrowserLauncher/src/wpewebkit/testing/testrunner.h:
    - TestRunner::Create
- BrowserLauncher/src/wpewebkit/testing/westerosfocusmanager.cpp:
    - WesterosFocusManager::Start
    - WesterosFocusManager::Stop
    - WesterosFocusManager::focusSurface
    - WesterosFocusManager::onRegistryGlobal
    - WesterosFocusManager::onSurfaceCreated
    - WesterosFocusManager::onSurfaceDestroyed
    - WesterosFocusManager::onSurfaceStatus
    - focusSurface
    - onRegistryGlobal
    - onSurfaceCreated
    - onSurfaceDestroyed
    - onSurfaceStatus
    - onWaylandEvent
    - registryGlobal
    - registryGlobalRemove
    - simpleshellGetSurfacesDone
    - simpleshellSurfaceCreated
    - simpleshellSurfaceDestroyed
    - simpleshellSurfaceId
- BrowserLauncher/tests/browserlauncher_test.cc:
    - toString
- BrowserLauncher/tests/browserlauncher_test.h:
    - BrowserLauncherTest::breakIfNeeded
    - BrowserLauncherTest::changeIntent
    - BrowserLauncherTest::changeLifecycleStateState
    - BrowserLauncherTest::createCompositor
    - BrowserLauncherTest::createMainLoop
    - BrowserLauncherTest::createServer
    - BrowserLauncherTest::destroyCompositor
    - BrowserLauncherTest::isPreloading
    - BrowserLauncherTest::launchBrowser
    - BrowserLauncherTest::onConnectionClosed
    - BrowserLauncherTest::onFireboltMessage
    - BrowserLauncherTest::onMessage
    - BrowserLauncherTest::onTestMessage
    - BrowserLauncherTest::sendFireboltMessage
    - BrowserLauncherTest::sendMessage
    - BrowserLauncherTest::sendTestMessage
    - BrowserLauncherTest::stopBrowser
    - BrowserLauncherTest::stopMainLoopAndServer
- BrowserLauncher/tests/lifecycle_tests.cc:
    - loadTestPage
    - sendWindowClose
    - sendWindowMinimize
    - LifecycleStateTest (SunnyDay, LaunchToActive, ResumeToActive, WindowClose, WindowMinimize, FirstFrame*)
- BrowserLauncher/tests/malformed_intent_tests.cc:
    - MalformedIntentTest::BrowserSurvivesMalformedInitialIntent
- BrowserLauncher/tests/media_capabilities_tests.cc:
    - HdrSupportTest (InitialHdrSetting, HdrSettingChange)
    - DecodingInfoTest::CodecSupport
    - GetDecodingInfoTestConfigs

## Open Queries
- Which target environment defines the authoritative performance thresholds for browser startup, load latency, and memory use?
- Should BrowserLauncher remain outside the WPEFramework plugin build, or should it be integrated into the root CMake component selection in a later change?
- Which externally documented WebKitBrowser JSON-RPC methods are part of the stable public contract?
- Are tracing or syslog metrics output the only supported logger implementations, or may deployments add custom implementations?
- The following statements were drafted from code inspection and have no direct source or documented backing; confirm or remove them:
    - Security: "Web Inspector endpoints SHALL only be enabled or exposed according to configured addresses and deployment policy."
    - Security: "Logging SHALL not require elevated privileges in application code."
    - Security: "External browser pages SHALL not implicitly receive privileges beyond the WPEFramework and WebKit interfaces implemented by the plugin."
    - Performance: "PerformanceMetrics uptime and load counters SHALL avoid resetting counters on each notification; counters SHALL represent the active observation interval." (the code resets the browser load counter in `BrowserObservable::Enable`.)
- Conformance Testing & Validation lists PerformanceMetrics, WebKitBrowser variant, and cookie/storage validation, but the repository contains no automated tests for them; only BrowserLauncher has tests. Should these be added or reworded as goals?
- The Conformance Testing & Validation test command (`cmake -DENABLE_TESTS=ON`) is not specific to the BrowserLauncher test target; confirm the exact build and test invocation.
- `PerformanceMetrics` observable destructors and the `PerformanceMetrics.h` `WebBrowserObservable` section were not fully inspected; confirm failed-load and HTTP-status reporting.
- Covered Code lists real symbols only. Names the script's method detector reports from local variables, lambdas, or call sites are intentionally not listed (for example `ifs`, `std::quoted`, `g_strcmp0`, `hangdetector`, `payloadStr`, `count`, `result`); these remain reported as orphaned. Should the detector be refined instead?
- No CI workflow in `.github/workflows/` builds or runs `browser_launcher_tests`. Should one be added?
- No numeric performance targets (launch time, memory ceiling) are defined for any component; the Performance section only describes what is measured.
- No security-specific tests, scans or audits exist beyond `MalformedIntentTest::BrowserSurvivesMalformedInitialIntent`. Should the Web Inspector default (`0.0.0.0:9224`) and the `SecurityAgent` token exposure be reviewed?
- `BrowserLauncher/src/wpewebkit/extensions/` (other than Badger) and `WebKitBrowser/WebKitBrowser.h` configuration classes are not mapped to methods in Covered Code.
_Resolved: the empty `webkit-browser` spec was removed; WebKitBrowser is covered by this spec._

## References
- `README.md`
- `CMakeLists.txt`
- `BrowserLauncher/README.md`
- `BrowserLauncher/docs/options.md`
- `WebKitBrowser/doc/WebKitBrowserPlugin.md`
- `PerformanceMetrics/PerformanceMetrics.h`
- `PerformanceMetrics/PerformanceMetrics.cpp`

## Change History
- 2026-12-24 - Copilot - Added repository-wide runtime specification covering WebKitBrowser, PerformanceMetrics, and BrowserLauncher.
- 2026-12-24 - openspec-templater - Restructured to match spec template.
- 2026-12-24 - Copilot - Expanded Covered Code to header and helper symbols; added interface inputs/outputs and examples, performance measurements, threat model, versioning scheme, and test-run documentation.
