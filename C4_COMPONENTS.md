### Level 3: Component Diagram for retroWAP

This diagram shows the internal components of the **retroWAP Browser Application** and how they interact.

```mermaid
C4Component
    title Component Diagram for retroWAP Browser Application

    Container_Boundary(app_boundary, "retroWAP Browser Application") {
        Component(mainwindow, "MainWindow", "Qt/C++", "Main UI container that orchestrates UI components and connects them to the Navigator.")
        Component(documentview, "DocumentView", "Qt/C++", "Renders WML cards, handles user input in forms, and decodes WBMP images.")
        Component(actionspanel, "ActionsPanel", "Qt/C++", "Displays and handles WML 'do' actions (buttons/links).")
        Component(bookmarkmanager, "BookmarkManager", "Qt/C++", "Manages user bookmarks and the 'Home' page setting, persisting them to disk.")
        Component(bookmarkspanel, "BookmarksPanel", "Qt/C++", "UI for viewing and managing bookmarks.")
        Component(debugpanel, "DebugPanel", "Qt/C++", "Provides developer tools like logs, response inspection, and WML deck tree view.")
        Component(thememanager, "ThemeManager", "Qt/C++", "Loads and applies custom CSS themes (QSS).")

        Component(navigator, "Navigator", "Qt/C++", "Core state machine. Manages navigation history, network requests, and the current WML state.")
        Component(wmlparser, "WmlParser", "Qt/C++", "Parses WML XML data into a structured WmlDeck model.")
        Component(wmlvariables, "WmlVariables", "Qt/C++", "Handles WML variable substitution and management ($var syntax).")
        Component(wmlmodel, "WmlModel", "C++ structs", "Data structures representing Decks, Cards, Nodes, and Actions.")

        Rel(mainwindow, navigator, "Uses", "Signals/Slots")
        Rel(mainwindow, documentview, "Contains/Controls")
        Rel(mainwindow, actionspanel, "Contains/Controls")
        Rel(mainwindow, bookmarkmanager, "Uses")
        Rel(mainwindow, debugpanel, "Contains/Controls")
        Rel(mainwindow, thememanager, "Uses")
        Rel(mainwindow, bookmarkspanel, "Contains/Controls")

        Rel(documentview, wmlmodel, "Renders from")
        Rel(documentview, wmlvariables, "Resolves variables via")
        
        Rel(navigator, wmlparser, "Uses to parse responses")
        Rel(navigator, wmlvariables, "Manages")
        Rel(navigator, wmlmodel, "Stores current")
        
        Rel(wmlparser, wmlmodel, "Creates")
    }

    System_Ext(wap_server, "WAP Server", "External server providing WML content and WBMP images.")
    Rel(navigator, wap_server, "Fetches WML via HTTP/HTTPS", "QNetworkAccessManager")
    Rel(documentview, wap_server, "Fetches WBMP images", "QNetworkAccessManager")

    Person(user, "User", "Retro enthusiast browsing WAP sites.")
    Rel(user, mainwindow, "Interacts with")
```

### Component Descriptions

- **MainWindow**: The central hub. It manages the layout, toolbars, and dockable widgets (`ActionsPanel`, `BookmarksPanel`, `DebugPanel`). It connects `Navigator` signals (like `deckReady`) to `DocumentView` and `ActionsPanel`.
- **Navigator**: The engine of the browser. It handles the history stack (`back`/`forward`), initiates network requests via `QNetworkAccessManager`, and maintains the current `WmlDeck` and `WmlVariables`.
- **DocumentView**: A custom scroll area that dynamically builds a widget tree from `WmlNode` structures. It handles inline WML elements, form inputs, and custom WBMP image decoding.
- **WmlParser**: Uses `QXmlStreamReader` to transform raw WML data into the `WmlDeck` object model. It is designed to be tolerant of common WML variations.
- **WmlVariables**: Implements the WML variable lifecycle, including substitution with optional browser-specific escapes.
- **BookmarkManager**: Handles the persistence of bookmarks and home page settings to the local file system.
- **ThemeManager**: Scans the `themes/` directory for JSON/QSS definitions to allow skinning the browser.
- **WmlModel**: A collection of lightweight structs (`WmlDeck`, `WmlCard`, `WmlAction`, `WmlNode`) that serve as the "Exchange Language" between the Parser, Navigator, and UI.
