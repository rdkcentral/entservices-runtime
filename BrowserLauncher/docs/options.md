# BrowserLauncher launch configuration reference

This page documents options exposed by `LaunchConfigInterface`, their defaults, and how BrowserLauncher uses it.

## Supplying configuration

BrowserLauncher reads `/package/rdk.config` by default. Use `--config=/path/to/rdk.config` to select another file and `--url=...` to change the initial page (default: `file:///package/index.html`).

The configuration file uses `configuration.options` for named options and `configuration.envs` for environment variables. Both contain entries with string `key` and `value` fields:

```json
{
  "configuration": {
    "options": [
      { "key": "enableConsoleLog", "value": "true" },
      { "key": "cookieAcceptPolicy", "value": "no-third-party" },
      { "key": "userScripts", "value": "scripts/bootstrap.js;scripts/helpers.js" },
      { "key": "localStorageQuotaBytes", "value": "-1" }
    ],
    "envs": [
      { "key": "MY_APP_SETTING", "value": "example" }
    ]
  }
}
```

### Precedence

Named options are applied in this order; later sources override earlier ones:

1. Built-in defaults.
2. `configuration.options` in the selected configuration file.
3. The launcher's `RUNTIME_CONFIG_OVERRIDES_JSON` environment variable.
4. The launcher's `APP_CONFIG_OVERRIDES_JSON` environment variable.
5. Command-line options, for example `--enableWebAudio=true`.

The two override variables contain flat JSON objects, not the configuration-file structure:

```sh
export RUNTIME_CONFIG_OVERRIDES_JSON='{"enableWebAudio":"true"}'
export APP_CONFIG_OVERRIDES_JSON='{"cookieAcceptPolicy":"never"}'
BrowserLauncher --config=/package/rdk.config --enableConsoleLog=false
```

Handling of values and errors:

- Override values may be strings, or JSON booleans and numbers, which are converted to strings. In the configuration file, `key` and `value` must both be JSON strings.
- Object, array, and null values in an override are skipped with a warning. An override that is not a JSON object is ignored with a warning. Empty override variables are ignored.
- Startup aborts on malformed JSON in the configuration file or an override variable. It also aborts if the configuration file lacks a `configuration` object, or if an `options` or `envs` entry lacks a string `key` or `value`.
- An absent or unreadable configuration file leaves the defaults in place.
- Unknown named options are logged and ignored.

### Value syntax

- **Boolean:** use lowercase `"true"` or `"false"`. The parser treats an empty string, `"false"`, and `"0"` as false; every other nonempty string is true. Command-line booleans take a value; they are not valueless switches.
- **Integer:** decimal text. Parsing uses `strtol` and is permissive: non-numeric text becomes `0`, and out-of-range values are truncated to `int`. Supply valid numbers within the ranges described for each option.
- **String:** passed through unchanged unless the consuming code interprets it as an enum.
- **File path:** relative paths are resolved against `/package`. An existing absolute path can also be used. A nonexistent path is warned about and becomes empty.
- **List of file paths:** a single semicolon-separated string, not a JSON array. Nonexistent entries are omitted. Empty entries (for example `a;;b`) resolve to the `/package` directory itself, so avoid them. For the CLI, quote the entire value, e.g. `--userScripts='scripts/a.js;scripts/b.js'`.

The default directories `/package` and `/runtime` are build-time constants.

The defaults listed below are the built-in named-option defaults.

To list the named options from the command line, run `BrowserLauncher --help-config`. The help text comes from `launchconfigoptions.h`.

## Option reference

Option names are case-sensitive and match the getter names in `LaunchConfigInterface`.

### Derived values and environment

The following fields are **not** accepted as named options in `configuration.options`, override JSON, or the CLI. They are populated from the launcher environment, `configuration.envs`, or filesystem information.

| Interface field | Type / source | Purpose |
| --- | --- | --- |
| `runtimeDir` | String; directory containing `/proc/self/exe`, falling back to `/runtime` | Locates the browser backend (`wpewebkit/libWpeWebKitBrowser.so`) and the WPE WebKit runtime libraries/executables. |
| `locale` | String; region part of the language derived from `LANG` | Set only when the derived language has a region, for example `GB` for `en_GB.UTF-8`. Empty otherwise. |
| `navigatorLanguage` | String; derived from the launcher's `LANG`; `"en"` if unset | Sets WebKit's preferred-language list to one entry when nonempty. Codeset suffixes are removed, `_` is converted to `-` after the language code, and a two-letter region is uppercased: `en_gb.UTF-8` becomes `en-GB`. |
| `browserEnvs` | Map of strings; `configuration.envs`, empty by default | Applied to the process environment after backend/platform setup, overwriting existing values. Can override generated runtime variables, but does not rerun earlier discovery/setup decisions. This is a map of environment-variable names to values. |
| `totalDiskSpaceBytes` | Unsigned byte count; total capacity of the filesystem containing the launcher's home directory; fallback 1048576 bytes | Used for local-storage estimation and IndexedDB quota calculation. It measures total capacity, not available/free bytes. |
| `fireboltEndpoint` | String; launcher's `FIREBOLT_ENDPOINT`, empty if unset | Firebolt WebSocket endpoint used by `BrowserController` for launch intent, lifecycle/focus events, and HDR capabilities. A nonempty endpoint is also injected as `window.__firebolt.endpoint`, independently of `enableFireboltExtension`. With no endpoint, the controller activates the page directly. |

`LANG`, `FIREBOLT_ENDPOINT`, and the override variables are read from the **launcher process environment** before the browser environment map is applied. Setting these names in `configuration.envs` does not change the derived values and does not add an override layer.

### Browser features

| Option | Type / default | Purpose |
| --- | --- | --- |
| `enableConsoleLog` | Boolean; `true` | Loads `libLogExtension.so` when available to forward page console messages to stdout with timestamp, severity, source, and line. Disabling it does not disable normal launcher/browser logs. |
| `enableNonCompositedWebGL` | Boolean; `false` | Enables non-composited WebGL rendering. |
| `enableMediaStream` | Boolean; `false` | Enables MediaStream support, and WebRTC on WebKit 2.38 or later. |
| `enableWebAudio` | Boolean; `false` | Enables the Web Audio API. |
| `enableSpatialNavigation` | Boolean; `false` | Enables directional navigation between focusable page elements. |
| `isHeadless` | Boolean; `false` | Selects `libWPEBackend-headless.so` instead of `libWPEBackend-default.so`. Existing `WPE_BACKEND_LIBRARY` or `browserEnvs` can override the selection. |
| `enableTesting` | Boolean; `false` | Allows TestRunner-prefixed messages and lazy test-runner creation **only when compiled with `ENABLE_TESTING`**. |
| `cookieAcceptPolicy` | String; `"no-third-party"` | Accept all cookies (`"always"`), none (`"never"`), or reject third-party cookies (`"no-third-party"`). Values are case-insensitive; unknown values warn and fall back to `"no-third-party"`. |
| `allowMixedContent` | Boolean; `true` | Allows insecure content to run and display within secure pages. |
| `allowFileURLsCrossAccess` | Boolean; `true` | Allows pages loaded from file URLs to access other file URLs. |
| `disableWebSecurity` | Boolean; `false` | Disables browser web-security restrictions. Use only for trusted applications. |

### Storage

| Option | Type / default | Purpose |
| --- | --- | --- |
| `enableLocalStorage` | Boolean; `true` | Enables HTML5/W3C local storage. |
| `localStorageQuotaBytes` | Integer bytes; `-1` means estimate | Sets the local-storage quota. Any negative value is replaced with the capacity-based estimate below; zero is passed through. |
| `enableServiceWorker` | Boolean; `false` | Sets the Service Worker preference and reserves 100 MB of the container memory budget for its web process, after a 50 MB network-process reserve. |
| `enableIndexedDB` | Boolean; `false` | Enables IndexedDB. |
| `indexedDBStorageQuotaRatio` | Integer percent; `-1` resolves to `50` | With IndexedDB enabled, sets the per-origin quota to this percentage of `totalDiskSpaceBytes`. Values `0`–`100` are retained; others become `50`. See [IndexedDB quota](#indexeddb-quota). |

### User agent and injected content

| Option | Type / default | Purpose |
| --- | --- | --- |
| `customUserAgent` | String; empty | If nonempty, uses this exact user-agent string, bypassing base selection and WPE suffix generation. Takes precedence over `customUserAgentBase`. |
| `customUserAgentBase` | String; empty | Base for UA generation when no full override is supplied; otherwise WebKit's existing UA is used. If the base lacks `WPE`, appends ` WPE/1.0` on WebKit >= 2.38 or ` WPE` on older versions. |
| `userScripts` | File-path list; empty | Reads JavaScript files in order and injects them into **all frames at document start**. |
| `userStyleSheets` | File-path list; empty | Reads CSS files in order and injects them into **all frames at user style level**. |
| `browserExtensions` | File-path list; empty | Adds native extension files to WebKit's temporary extension directory via basename-based symlinks. Missing files and symlink failures are logged; duplicate basenames do not replace existing entries. |
| `enableFireboltExtension` | Boolean; `true` | Requests `libFireboltExtension.so` **only with a nonempty `fireboltEndpoint`**, and supplies that endpoint to it. Disabling this does not disable the controller's Firebolt connection or endpoint-script injection. |
| `enableBadger` | Boolean; `false` | Independently requests `libBadgerExtension.so`, which provides `ServiceManager` in the main frame. |

### Responsiveness, memory, and lifecycle

| Option | Type / default | Purpose |
| --- | --- | --- |
| `maxUnresponsiveTimeMs` | Integer milliseconds; `60000` | Watchdog threshold for consecutive unresponsive web-process replies. Converted to whole seconds and checked every 5 seconds; triggers only when accumulated duration exceeds the threshold. A responsive reply resets the count. |
| `enableGpuMemLimiting` | Boolean; `true` | Reads the GPU cgroup limit and, if available, sets `WPE_POLL_MAX_MEMORY_GPU` and its usage-file variable. Read limits are clamped to 100–2048 MB. |
| `maxMemorySavingIterations` | Integer; `3` | Maximum critical memory-pressure events per hidden cycle, shared by lifecycle V1/V2. `0` disables this timer. First event is immediate, then delays increase logarithmically; saving continues only while hidden/frozen. |
| `enableLifecycle2` | Boolean; `true` | Sets WebKit's `enable-page-lifecycle` property when available. Unsupported true warns and falls back to lifecycle V1. |
| `memoryMonitorUseContainerMode` | Boolean; `true` | Requests container-mode memory-pressure monitoring on WebKit 2.38 or later when supported. When false, the monitor mode is left at the WebKit default. |
| `opportunisticSweepingAndGC` | Boolean; `true` | Sets `opportunistic-sweeping-and-gc`. Has no effect unless WebKit is 2.46 or later and exposes the property. |

### Page-load failures

| Option | Type / default | Purpose |
| --- | --- | --- |
| `loadFailurePolicy` | Policy string; `"terminate"` | For main-page load failures: `"ignore"` logs and lets the event propagate; `"display"` loads alternate error HTML; `"terminate"` requests that the view close. Case-sensitive; unrecognized strings become `"terminate"`. HTTP status errors (e.g. 404), iframe failures, and resource failures are not covered. |
| `loadFailureErrorPage` | File path; empty | HTML page for the `"display"` policy. If absent/unreadable, uses the compiled `/org/rdk/browser/error.html` resource, then minimal `<html><body>Error</body></html>` if the resource is unavailable. Not used by the other policies. |

## Local-storage quota estimation

Any negative `localStorageQuotaBytes` value requests an estimate from the total capacity of the filesystem containing the launcher's home directory, not its currently free space:

| Filesystem capacity | Estimated quota |
| --- | --- |
| Up to 1 MiB | 150 KiB (153600 bytes) |
| More than 1 MiB, up to 2 MiB | 350 KiB (358400 bytes) |
| More than 2 MiB, up to 3 MiB | 570 KiB (583680 bytes) |
| More than 3 MiB | 770 KiB (788480 bytes) |

If filesystem statistics cannot be read, the capacity falls back to 1 MiB, giving a 150 KiB estimate. The estimator assumes one local-storage database/file and leaves room for browser data and SQLite overhead. The quota applies separately to each local-storage file; applications using multiple files/origins may need an explicit quota.

> **Known limitation:** `totalDiskSpaceBytes` is a 32-bit unsigned value, and the estimator converts it to a signed `int`. Capacities of 2 GiB or more can therefore appear negative and yield the 150 KiB estimate, and capacities above 4 GiB wrap around. On devices with large home filesystems, set `localStorageQuotaBytes` explicitly. The same truncation affects the IndexedDB quota below.

## IndexedDB quota

Applies only when `enableIndexedDB` is `true`. The per-origin quota is `indexedDBStorageQuotaRatio` percent of `totalDiskSpaceBytes`. A warning is logged if it is under 5 MB, because WebKit may let IndexedDB grow to 5 MB regardless.

- **WebKit before 2.46:** the quota is passed as `per-origin-storage-quota`.
- **WebKit 2.46 or later:** the ratio is passed as `origin-storage-ratio`, with `total-storage-ratio` fixed at 90% and `volume-capacity-override` set to `totalDiskSpaceBytes`.

## Source map

- [`launchconfiginterface.h`](../src/launchconfiginterface.h): interface and types.
- [`launchconfigoptions.h`](../src/launchconfigoptions.h): named options, built-in defaults, and derived/environment fields.
- [`launchconfig.cpp`](../src/launchconfig.cpp): file parsing, overrides, path resolution, language derivation, and quota estimation.
- [`main.cpp`](../src/main.cpp): command-line arguments, override precedence, and runtime-library discovery.
- [`browsercontroller.cpp`](../src/browsercontroller.cpp): Firebolt connection and lifecycle integration.
- [`wpewebkitconfig.cpp`](../src/wpewebkit/wpewebkitconfig.cpp): WebKit preferences, process environment, user-agent generation, and injected content.
- [`wpewebkitbrowser.cpp`](../src/wpewebkit/wpewebkitbrowser.cpp) and [`wpewebkitview.cpp`](../src/wpewebkit/wpewebkitview.cpp): browser lifecycle, watchdog/memory handling, and load-failure handling.
- [`wpewebkit_2.38.h`](../src/wpewebkit/wpewebkit_2.38.h) and [`wpewebkit_2.46.h`](../src/wpewebkit/wpewebkit_2.46.h): version-specific compatibility wrappers.
