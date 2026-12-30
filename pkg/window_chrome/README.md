# window_chrome

Standard pure-Blood window-chrome service exported by the `bloody-apps` pure-Blood
WindowHost backends (macOS and Linux). Apps that draw their own title bar depend on
this package, `provide { window_chrome.WindowChrome }`, call `set_custom_chrome(host, 1)`
after opening the main window, and drive `minimize`, `zoom`, `move_by`, and `drag_*`
from their header controls.

`stub.c` supplies weak no-op definitions so native test/CI links without an injected
pure-Blood host still succeed; packaged apps link the strong host implementations.
