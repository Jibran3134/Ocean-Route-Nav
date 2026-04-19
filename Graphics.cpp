#include <SFML/Graphics.hpp>
#include <cmath>
#include <string>
#include <sstream>
#include <fstream>
#include "Graphics_header.h"
#include "Main_header.h"

using namespace std;

Vector<Port> loadDataFromFile(Graph &g, HashMap& portMap)
{
    Vector<float> xs, ys;
    Vector<int> ch;
    Vector<int> dis;
    Vector<string> Sport, Desport, dtime, atime, dDate, ShippingLine;
    Vector<string> v_name;
    Vector<int> Fuel, Cost;
    ifstream obj1("Coordinates.txt");
    float x, y;
    string s;
    // Load Coordinates
    while (obj1 >> s >> x >> y)
    {
        xs.push_back(x);
        ys.push_back(y);
    }

    obj1.close();

    // Load Port Info
    ifstream obj2("PortCharges.txt");
    string portname;
    int charges;
    while (obj2 >> portname >> charges)
    {
        v_name.push_back(portname);
        ch.push_back(charges);
    }
    obj2.close();

    // Load Route Info
    ifstream obj3("Routes.txt");
    string sourcePort, destinationPort, departureDate, departureTime, arrivalTime, shippingLine;
    int distance;

    while (obj3 >> sourcePort >> destinationPort >> departureDate >> departureTime >> arrivalTime >> distance >> shippingLine)
    {
        dis.push_back(distance);
        Sport.push_back(sourcePort);
        Desport.push_back(destinationPort);
        dDate.push_back(departureDate);
        dtime.push_back(departureTime);
        atime.push_back(arrivalTime);
        ShippingLine.push_back(shippingLine);
    }

    obj3.close();

    Vector<Port> ports;
    int k = 0;

    static int id = 0,
               idx = 0;
    while (idx < v_name.size())
    {
        ports.push_back(Port(id, v_name[idx], ch[idx], xs[idx], ys[idx])); 
        portMap[id++] = v_name[idx++];
    }
    while (k < Sport.size())
    {
        int from = 0; int to = 0;
        Vector<int> keys = portMap.getKeys();
        for (int ki = 0; ki < keys.size(); ki++) {
            int key = keys[ki];
            if (portMap[key] == Sport[k])
                from = key;
            if (portMap[key] == Desport[k])
                to = key;
        }
        g.addEdge(from, Route(to, dis[k], dtime[k], dDate[k], atime[k], ShippingLine[k]));
        k++;
    }

    return ports;
}

void displayMap(Graph& g, const Vector<Port>& ports, const HashMap& portMap)
{
    sf::View mapView(sf::FloatRect(0.f, 0.f, 1000.f, 600.f));
    mapView.setViewport(sf::FloatRect(0.f, 0.f, 1000.f / 1340.f, 1.f));

    sf::RenderWindow window(sf::VideoMode(1340, 600), "OceanWave");

    sf::View menuView = window.getDefaultView();

    sf::Texture bgTexture;
    if (!bgTexture.loadFromFile("bg1.png"))
    {
        cout << "Failed to load background image\n";
    }
    sf::Sprite bgSprite;
    bgSprite.setTexture(bgTexture);
    bgSprite.setScale(1000.0f / bgTexture.getSize().x, 600.0f / bgTexture.getSize().y);

    sf::Font font;
    if (!font.loadFromFile("arial.ttf"))
    {
        cout << "Unable to load the font";
    }

    sf::Text title("Ocean Route Navigation ", font, 40);
    title.setFillColor(sf::Color(255, 0, 255));
    title.setStyle(sf::Text::Bold);
    title.setPosition(330.0f, 20.0f);

    Vector<sf::Vector2f> portPos;
    for (size_t i = 0; i < ports.size(); i++)
    {
        portPos.push_back(sf::Vector2f(ports[i].x, ports[i].y + 60.0f));
    }

    sf::CircleShape port(3.5f);
    port.setFillColor(sf::Color(255, 0, 255));
    port.setOrigin(5, 5);
    sf::Text label;
    label.setFont(font);

    label.setCharacterSize(10);
    label.setFillColor(sf::Color::White);

    // Menu buttons
    Vector<Button> buttons;
    Vector<string> labels;
    labels.push_back("Book a Ship");
    labels.push_back("Find Shortest Route");
    labels.push_back("Find Cheapest Route");
    labels.push_back("Build Multi-leg Route");
    labels.push_back("Filter by Company");
    labels.push_back("Toggle Legend");
    labels.push_back("Exit");


    float buttonWidth = 300;
    float buttonHeight = 40;
    float spacing = 10;
    float startY = 80;

      sf::Color buttonColor = sf::Color(20, 20, 20);
    sf::Color buttonTextColor = sf::Color(255, 215, 0);
    sf::Color highlightColor = sf::Color(255, 230, 100);
    sf::Color menuColor = sf::Color(10, 10, 10);
    sf::Color menuTitleColor = sf::Color(255, 215, 0);
    sf::Color edgeColor = sf::Color::Red;

    sf::RectangleShape menuPanel(sf::Vector2f(340, 600));
    menuPanel.setFillColor(menuColor); // Dark modern background
    menuPanel.setPosition(1000, 0);

    sf::Text menuTitle("Main Menu", font, 28);
    menuTitle.setFillColor(menuTitleColor);
    float titleX = 1000 + (340 - menuTitle.getLocalBounds().width) / 2;
    menuTitle.setPosition(titleX, 15);

    for (int i = 0; i < labels.size(); i++) {
        Button btn;
        btn.rect.setSize(sf::Vector2f(buttonWidth, buttonHeight));
        btn.rect.setFillColor(buttonColor);
        btn.rect.setPosition(1000 + 20, startY + i * (buttonHeight + spacing));
        btn.rect.setOutlineThickness(0);

        btn.text.setFont(font);
        btn.text.setString(labels[i]);
        btn.text.setCharacterSize(16);
        btn.text.setFillColor(buttonTextColor);
        btn.text.setPosition(btn.rect.getPosition().x + 15, btn.rect.getPosition().y + 8);

        buttons.push_back(btn);
    }


    int selectedIndex = 0; // Currently selected button
    buttons[selectedIndex].rect.setOutlineColor(highlightColor);
    buttons[selectedIndex].rect.setOutlineThickness(3);

    // --- Initialize Sound Manager ---
    SoundManager sounds;
    sounds.load();

    float zoomFactor = 1.f;         // TRACK CURRENT ZOOM
    const float minZoomFactor = 1.f; // DO NOT ZOOM OUT PAST ORIGINAL

    sf::Vector2f panOffset(0.f, 0.f);
    sf::View originalMapView = mapView;
    bool dragging = false;
    Vector<Vector<int>> activeRoutes;
    Vector<Vector<int>> bookedRoutes;
    int highlightedIndex = 0;
    bool selectingRoute = false;
 
    FilterState filterState;
    RouteLeg* currentMultiLegRoute = nullptr;
    bool showCompanyFilter = false;
    int companyFilterIndex = 0;
    Vector<string> companyList;
    companyList.push_back("All");
    companyList.push_back("MaerskLine");
    companyList.push_back("HapagLloyd");
    companyList.push_back("CMA_CGM");
    companyList.push_back("COSCO");
    companyList.push_back("Evergreen");
    companyList.push_back("MSC");
    companyList.push_back("ZIM");
    companyList.push_back("YangMing");
    companyList.push_back("PIL");
    companyList.push_back("ONE");
    
    // --- PortDock array for ship queue management ---
    Vector<PortDock> portDocks;
    for (int i = 0; i < ports.size(); i++) {
        portDocks.push_back(PortDock(ports[i].name, ports[i].id, ports[i].charge));
    }
    
    bool multiLegMode = false;
    int multiLegSourcePort = -1;
    int multiLegDestPort = -1;
    int multiLegCurrentPort = -1;
    Vector<int> multiLegPath;
    Vector<Vector<int>> allValidPaths; // All valid paths from source to dest
    int hoveredPortIndex = -1;
    string helperText = "";
    
    bool multiLegConfirmation = false;     // Shows confirmation after path is built
    int confirmSelection = 0;               // 0 = Book, 1 = Cancel

    ShipAnimation shipAnim;
    sf::Clock animClock;
    Vector<int> animPath;  
    int animLegIndex = 0; 
    bool animating = false;

    // --- Dijkstra Animation ---
    bool dijkstraAnimating = false;       
    Vector<bool> dijkstraVisited;         
    int dijkstraCurrentNode = -1;         
    Vector<int> dijkstraParent;           
    Vector<int> dijkstraDist;            
    Vector<int> dijkstraPath;            
    int dijkstraTargetNode = -1;          
    int dijkstraSourceNode = -1;        
    sf::Clock dijkstraClock;              // Timer for animation steps
    float dijkstraStepDelay = 0.4f;       // Seconds between edge evaluations (faster)
    int dijkstraStep = 0;                 // Current step in animation
    int dijkstraMode = 0;                 // 0 = time, 1 = cost
    bool dijkstraShowingPath = false;    
    int dijkstraEdgeIndex = 0;           
    bool dijkstraEvaluatingEdges = false; 
    Route* dijkstraCurrentEdge = nullptr; // Edge currently being highlighted
    bool dijkstraPathReady = false;        // Path found, waiting for Enter or ESC


    sf::Vector2i lastMousePos;
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();
            
            // Block input during Dijkstra animation (except ESC to cancel)
            if (dijkstraAnimating) {
                if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
                    dijkstraAnimating = false;
                    dijkstraPathReady = false;
                    for (int i = 0; i < g.V; i++)
                        for (auto& e : g.adj[i])
                            e.visible = false;
                }
                continue;  // Skip all other input during animation
            }
            
            // --- Dijkstra Path Ready - waiting for Enter to simulate or ESC to cancel ---
            if (dijkstraPathReady) {
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Enter) {
                        // Start ship animation on the found path
                        Vector<int> orderedPath;
                        for (int i = dijkstraPath.size() - 1; i >= 0; i--)
                            orderedPath.push_back(dijkstraPath[i]);
                        
                        animPath = orderedPath;
                        animLegIndex = 0;
                        animating = true;
                        animClock.restart();
                        
                        if (animPath.size() >= 2) {
                            int fromPort = animPath[0];
                            int toPort = animPath[1];
                            string company = "";
                            string depTime = "", arrTime = "";
                            int cost = 0;
                            for (auto& e : g.adj[fromPort]) {
                                if (e.to == toPort) {
                                    company = e.shippingCompany;
                                    depTime = e.departureTime;
                                    arrTime = e.arrivalTime;
                                    cost = e.fuelCost;
                                    break;
                                }
                            }
                            shipAnim.start(portPos[fromPort].x, portPos[fromPort].y,
                                          portPos[toPort].x, portPos[toPort].y, company);
                            shipAnim.shipColor = getCompanyColor(company);
                            shipAnim.setRouteInfo(portMap.at(fromPort), portMap.at(toPort), 
                                                 depTime, arrTime, cost);
                            shipAnim.totalLegs = animPath.size() - 1;
                        }
                        dijkstraPathReady = false;
                    }
                    else if (event.key.code == sf::Keyboard::Escape) {
                        // Cancel and return to menu - full state reset
                        dijkstraPathReady = false;
                        dijkstraAnimating = false;
                        dijkstraShowingPath = false;
                        selectingRoute = false;
                        animating = false;
                        animPath.clear();
                        animLegIndex = 0;
                        for (int i = 0; i < g.V; i++)
                            for (auto& e : g.adj[i])
                                e.visible = false;
                        currentMultiLegRoute = nullptr;
                        filterState.showMultiLeg = false;
                    }
                }
                continue;  // Block other input while waiting for decision
            }
            
            // Block input during ship animation (D to dismiss at destination, ESC to cancel)
            if (animating) {
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::D && shipAnim.reachedFinalDest) {
                        // Dismiss animation at destination - full state reset
                        animating = false;
                        shipAnim.reachedFinalDest = false;
                        shipAnim.active = false;
                        shipAnim.docking = false;
                        shipAnim.readyForNextLeg = false;
                        animLegIndex = 0;
                        animPath.clear();
                        currentMultiLegRoute = nullptr;
                        filterState.showMultiLeg = false;
                        selectingRoute = false;
                        dijkstraPathReady = false;
                        for (int i = 0; i < g.V; i++)
                            for (auto& e : g.adj[i])
                                e.visible = false;
                    }
                    if (event.key.code == sf::Keyboard::Escape) {
                        // Cancel animation midway - full state reset
                        animating = false;
                        shipAnim.active = false;
                        shipAnim.docking = false;
                        shipAnim.readyForNextLeg = false;
                        shipAnim.reachedFinalDest = false;
                        animLegIndex = 0;
                        animPath.clear();
                        currentMultiLegRoute = nullptr;
                        filterState.showMultiLeg = false;
                        selectingRoute = false;
                        dijkstraPathReady = false;
                        for (int i = 0; i < g.V; i++)
                            for (auto& e : g.adj[i])
                                e.visible = false;
                    }
                }
                continue;  // Skip all other input during animation
            }
            
            // --- Multi-leg Confirmation Mode Controls (MUST be early to block menu) ---
            if (multiLegConfirmation && event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::Down) {
                    confirmSelection = (confirmSelection + 1) % 2;  // Toggle between 0 and 1
                    sounds.playHover();  // Play hover sound on selection change
                }
                else if (event.key.code == sf::Keyboard::Enter) {
                    sounds.playClick();  // Play click sound on confirm
                    if (confirmSelection == 0) {
                        // Book the path - start animation
                        // Copy path to animPath BEFORE clearing multiLegPath
                        animPath.clear();
                        for (int i = 0; i < multiLegPath.size(); i++) {
                            animPath.push_back(multiLegPath[i]);
                        }
                        bookedRoutes.push_back(animPath);
                        animLegIndex = 0;
                        animating = true;
                        multiLegConfirmation = false;
                        filterState.showMultiLeg = false;  // Hide panel during animation
                        animClock.restart();
                        
                        // Create route linked list with layover calculations
                        currentMultiLegRoute = createRouteLinkedList(animPath, &g, portMap);
                        
                        if (animPath.size() >= 2) {
                            // Use first leg from RouteLeg for data
                            RouteLeg* firstLeg = currentMultiLegRoute;
                            if (firstLeg != nullptr) {
                                int fromPort = animPath[0];
                                int toPort = animPath[1];
                                shipAnim.start(portPos[fromPort].x, portPos[fromPort].y,
                                              portPos[toPort].x, portPos[toPort].y, firstLeg->company);
                                shipAnim.shipColor = getCompanyColor(firstLeg->company);
                                shipAnim.setRouteInfo(firstLeg->sourcePort, firstLeg->destPort,
                                    firstLeg->departureTime, firstLeg->arrivalTime,
                                    firstLeg->cost, firstLeg->layoverMinutes, firstLeg->portCharge);
                            }
                            shipAnim.totalLegs = animPath.size() - 1;
                        }
                        multiLegPath.clear();
                    } else {
                        // Cancel - hide routes and reset
                        for (int i = 0; i < g.V; i++)
                            for (auto& e : g.adj[i])
                                e.visible = false;
                        currentMultiLegRoute = nullptr;
                        filterState.showMultiLeg = false;
                        multiLegConfirmation = false;
                        multiLegPath.clear();
                    }
                }
                else if (event.key.code == sf::Keyboard::Escape) {
                    // Cancel on ESC
                    multiLegConfirmation = false;
                    for (int i = 0; i < g.V; i++)
                        for (auto& e : g.adj[i])
                            e.visible = false;
                    currentMultiLegRoute = nullptr;
                    filterState.showMultiLeg = false;
                    multiLegPath.clear();
                }
                continue;  // Block all other input during confirmation
            }
            
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                // Check for multi-leg mode route selection
                if (multiLegMode) {
                    window.setView(mapView);
                    sf::Vector2f clickPos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
                    
                    // First check if clicked on an already-added edge (for removal)
                    bool removedEdge = false;
                    for (int pathIdx = 0; pathIdx < multiLegPath.size() - 1; pathIdx++) {
                        int u = multiLegPath[pathIdx];
                        int v = multiLegPath[pathIdx + 1];
                        if (isMouseNearLine(portPos[u], portPos[v], clickPos, 5.f)) {
                            // Remove this edge and all edges after it
                            // Keep path up to and including u (the source of clicked edge)
                            while (multiLegPath.size() > pathIdx + 1) {
                                multiLegPath.pop_back();
                            }
                            multiLegCurrentPort = u; // Go back to source of deleted edge
                            
                            // Hide all routes
                            for (int i = 0; i < g.V; i++)
                                for (auto& e : g.adj[i])
                                    e.visible = false;
                            
                            // Show edges in current path (if any remain)
                            for (int i = 0; i < multiLegPath.size() - 1; i++) {
                                int from = multiLegPath[i];
                                int to = multiLegPath[i + 1];
                                for (auto& e : g.adj[from])
                                    if (e.to == to) e.visible = true;
                            }
                            
                            // Show all available routes from SOURCE port of deleted edge (only valid paths)
                            for (auto& e : g.adj[u]) {
                                bool alreadyVisited = false;
                                for (int p : multiLegPath) {
                                    if (e.to == p) { alreadyVisited = true; break; }
                                }
                                if (alreadyVisited) continue;
                                
                                // Check if this edge continues any valid path from current position
                                bool isValidNext = false;
                                for (auto& validPath : allValidPaths) {
                                    for (int vi = 0; vi < validPath.size() - 1; vi++) {
                                        if (validPath[vi] == u && validPath[vi + 1] == e.to) {
                                            // Check if our current path matches valid path up to this point
                                            bool matches = true;
                                            if (multiLegPath.size() <= vi + 1) {
                                                for (int mi = 0; mi < multiLegPath.size(); mi++) {
                                                    if (multiLegPath[mi] != validPath[mi]) {
                                                        matches = false;
                                                        break;
                                                    }
                                                }
                                            } else {
                                                matches = false;
                                            }
                                            if (matches) {
                                                isValidNext = true;
                                                break;
                                            }
                                        }
                                    }
                                    if (isValidNext) break;
                                }
                                if (isValidNext) e.visible = true;
                            }
                            
                            removedEdge = true;
                            break;
                        }
                    }
                    
                    if (!removedEdge) {
                        // Check if clicked on any visible route from current port
                        bool foundRoute = false;
                        for (auto& route : g.adj[multiLegCurrentPort]) {
                            if (route.visible && route.to >= 0 && route.to < (int)portPos.size()) {
                                // Skip if this port is already in path (prevent backtracking)
                                bool alreadyInPath = false;
                                for (int p : multiLegPath) {
                                    if (route.to == p) { alreadyInPath = true; break; }
                                }
                                if (alreadyInPath) continue;
                                
                                if (isMouseNearLine(portPos[multiLegCurrentPort], portPos[route.to], clickPos, 5.f)) {
                                    // Keep the clicked edge visible permanently
                                    route.visible = true;
                                    
                                    // Add this port to path
                                    multiLegPath.push_back(route.to);
                                    multiLegCurrentPort = route.to;
                                    
                                    // Hide non-path routes only
                                    for (int i = 0; i < g.V; i++) {
                                        for (auto& e : g.adj[i]) {
                                            // Check if this edge is in our path
                                            bool inPath = false;
                                            for (int pi = 0; pi < multiLegPath.size() - 1; pi++) {
                                                if (i == multiLegPath[pi] && e.to == multiLegPath[pi + 1]) {
                                                    inPath = true;
                                                    break;
                                                }
                                            }
                                            if (!inPath) e.visible = false;
                                        }
                                    }
                                    
                                    // Check if reached destination
                                    if (multiLegCurrentPort == multiLegDestPort) {
                                        // Build complete - create linked list and show confirmation
                                        currentMultiLegRoute = createRouteLinkedList(multiLegPath, &g, portMap);
                                        filterState.showMultiLeg = true;
                                        multiLegMode = false;
                                        multiLegConfirmation = true;  // Show confirmation UI
                                        confirmSelection = 0;          // Default to "Book"
                                        sounds.playRoute();  // Play route sound when path is complete
                                        
                                        // Show all path edges at end
                                        for (int i = 0; i < multiLegPath.size() - 1; i++) {
                                            int from = multiLegPath[i];
                                            int to = multiLegPath[i + 1];
                                            for (auto& e : g.adj[from])
                                                if (e.to == to) e.visible = true;
                                        }
                                    } else {
                                        // Show only edges that continue valid paths from current position
                                        for (auto& e : g.adj[multiLegCurrentPort]) {
                                            bool alreadyVisited = false;
                                            for (int p : multiLegPath) {
                                                if (e.to == p) { alreadyVisited = true; break; }
                                            }
                                            if (alreadyVisited) continue;
                                            
                                            // Check if this edge continues any valid path
                                            bool isValidNext = false;
                                            for (auto& validPath : allValidPaths) {
                                                // Find where we are in this valid path
                                                for (int vi = 0; vi < validPath.size() - 1; vi++) {
                                                    if (validPath[vi] == multiLegCurrentPort && validPath[vi + 1] == e.to) {
                                                        // Check if our current path matches the valid path up to this point
                                                        bool matches = true;
                                                        if (multiLegPath.size() <= vi + 1) {
                                                            for (int mi = 0; mi < multiLegPath.size(); mi++) {
                                                                if (multiLegPath[mi] != validPath[mi]) {
                                                                    matches = false;
                                                                    break;
                                                                }
                                                            }
                                                        } else {
                                                            matches = false;
                                                        }
                                                        if (matches) {
                                                            isValidNext = true;
                                                            break;
                                                        }
                                                    }
                                                }
                                                if (isValidNext) break;
                                            }
                                            if (isValidNext) e.visible = true;
                                        }
                                    }
                                    foundRoute = true;
                                    break;
                                }
                            }
                        }
                    }
                    window.setView(menuView);
                }
                // Always allow dragging
                dragging = true;
                lastMousePos = sf::Mouse::getPosition(window);
            }
            else if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
                dragging = false;
            }
            else if (event.type == sf::Event::MouseMoved && dragging) {
                sf::Vector2i mousePos = sf::Mouse::getPosition(window);
                sf::Vector2f delta = sf::Vector2f(lastMousePos - mousePos);
                mapView.move(delta.x * zoomFactor, delta.y * zoomFactor);
                mapView.setCenter(clampViewCenter(mapView, mapView.getCenter(), 1000.f, 600.f));

                lastMousePos = mousePos;
            }
            else if (event.type == sf::Event::KeyPressed) {
                if (selectingRoute) {
                    if (event.key.code == sf::Keyboard::Left) {
                        highlightedIndex = (highlightedIndex - 1 + activeRoutes.size()) % activeRoutes.size();
                    }
                    else if (event.key.code == sf::Keyboard::Right) {
                        highlightedIndex = (highlightedIndex + 1) % activeRoutes.size();
                    }
                    else if (event.key.code == sf::Keyboard::Enter) {
                        if (!activeRoutes.empty()) {
                            bookedRoutes.push_back(activeRoutes[highlightedIndex]);
                            
                            // --- Start Ship Animation ---
                            animPath = activeRoutes[highlightedIndex];
                            animLegIndex = 0;
                            animating = true;
                            animClock.restart();
                            if (animPath.size() >= 2) {
                                int fromPort = animPath[0];
                                int toPort = animPath[1];
                                // Get route info for animation
                                string company = "";
                                string depTime = "", arrTime = "";
                                int cost = 0;
                                for (auto& e : g.adj[fromPort]) {
                                    if (e.to == toPort) {
                                        company = e.shippingCompany;
                                        depTime = e.departureTime;
                                        arrTime = e.arrivalTime;
                                        cost = e.fuelCost;
                                        break;
                                    }
                                }
                                shipAnim.start(portPos[fromPort].x, portPos[fromPort].y,
                                              portPos[toPort].x, portPos[toPort].y, company);
                                shipAnim.shipColor = getCompanyColor(company);
                                shipAnim.setRouteInfo(portMap.at(fromPort), portMap.at(toPort), 
                                                     depTime, arrTime, cost);
                                shipAnim.totalLegs = animPath.size() - 1;
                            }
                            
                            selectingRoute = false;
                            // Keep route visible for animation
                            for (int i = 0; i < animPath.size() - 1; i++) {
                                int u = animPath[i];
                                int v = animPath[i + 1];
                                for (auto& e : g.adj[u])
                                    if (e.to == v) e.visible = true;
                                    
                            }
                        }
                    }
                    // Update highlights
                    if (selectingRoute && !activeRoutes.empty()) {
                        for (int i = 0; i < g.V; i++)
                            for (auto& e : g.adj[i])
                                e.visible = false;

                        const Vector<int>& p = activeRoutes[highlightedIndex];
                        for (int i = 0; i < p.size() - 1; i++) {
                            int u = p[i];
                            int v = p[i + 1];
                            for (auto& e : g.adj[u])
                                if (e.to == v) e.visible = true;
                        }
                        // Update multi-leg linked list for current selection
                        currentMultiLegRoute = createRouteLinkedList(activeRoutes[highlightedIndex], &g, portMap);
                    }
                }
                else {
                    // Company filter navigation takes priority
                    if (showCompanyFilter) {
                        // Only handle company filter navigation when filter is open
                        if (event.key.code == sf::Keyboard::Down) {
                            companyFilterIndex = (companyFilterIndex + 1) % companyList.size();
                        }
                        else if (event.key.code == sf::Keyboard::Up) {
                            companyFilterIndex = (companyFilterIndex - 1 + companyList.size()) % companyList.size();
                        }
                        else if (event.key.code == sf::Keyboard::Enter) {
                            // Apply filter
                            filterState.selectedCompany = companyList[companyFilterIndex];
                            if (filterState.selectedCompany == "All") {
                                filterState.selectedCompany = "";
                                filterState.filterActive = false;
                            } else {
                                filterState.filterActive = true;
                            }
                            // Update route visibility based on filter
                            for (int i = 0; i < g.V; i++) {
                                for (auto& e : g.adj[i]) {
                                    if (filterState.filterActive) {
                                        e.visible = (e.shippingCompany == filterState.selectedCompany);
                                    } else {
                                        e.visible = false;
                                    }
                                }
                            }
                            showCompanyFilter = false;
                        }
                        else if (event.key.code == sf::Keyboard::Escape) {
                            // Close company filter and return to main menu
                            showCompanyFilter = false;
                        }
                        // Don't process other keys when company filter is open
                    }
                    // Only allow main menu navigation when company filter is NOT open
                    else {
                        if (event.key.code == sf::Keyboard::Down) {
                            buttons[selectedIndex].rect.setOutlineColor(sf::Color::Transparent);
                            buttons[selectedIndex].rect.setOutlineThickness(0);
                            selectedIndex = (selectedIndex + 1) % buttons.size();
                            buttons[selectedIndex].rect.setOutlineColor(highlightColor);
                            buttons[selectedIndex].rect.setOutlineThickness(4);
                            sounds.playHover();  // Play hover sound
                        }
                        else if (event.key.code == sf::Keyboard::Up) {
                            buttons[selectedIndex].rect.setOutlineColor(sf::Color::Transparent);
                            buttons[selectedIndex].rect.setOutlineThickness(0);
                            selectedIndex = (selectedIndex - 1 + buttons.size()) % buttons.size();
                            buttons[selectedIndex].rect.setOutlineColor(highlightColor);
                            buttons[selectedIndex].rect.setOutlineThickness(4);
                            sounds.playHover();  // Play hover sound
                        }
                        else if (event.key.code == sf::Keyboard::Enter) {
                            sounds.playClick();  // Play click sound
                            if (labels[selectedIndex] == "Exit") window.close();
                            if (labels[selectedIndex] == "Show Ports") {
                                for (int i = 0; i < g.V && i < (int)portPos.size(); i++)
                                {
                                    for (auto& route : g.adj[i])
                                    {
                                        route.visible = 0;                       
                                    }
                                }
                            }
                            if (labels[selectedIndex] == "Book a Ship") {
                                activeRoutes = bookRoutes(&g, portMap, 0);
                                highlightedIndex = 0;
                                selectingRoute = true;
                                    for (int i = 0; i < g.V; i++)
                                        for (auto& e : g.adj[i])
                                            e.visible = false;
                                    // mark only the FIRST path visible by default
                                    if (!activeRoutes.empty())
                                    {
                                        for (int i = 0; i < activeRoutes[0].size() - 1; i++)
                                        {
                                            int u = activeRoutes[0][i];
                                            int v = activeRoutes[0][i + 1];

                                            for (auto& e : g.adj[u])
                                                if (e.to == v) e.visible = true;
                                        }
                                        // Create multi-leg linked list for display
                                        currentMultiLegRoute = createRouteLinkedList(activeRoutes[0], &g, portMap);
                                        sounds.playRoute();  // Play route sound
                                        filterState.showMultiLeg = true;
                                    }
                            }
                            // --- Find Shortest Route (with Dijkstra Animation) ---
                            if (labels[selectedIndex] == "Find Shortest Route" || 
                                labels[selectedIndex] == "Find Cheapest Route") {
                                
                                dijkstraMode = (labels[selectedIndex] == "Find Shortest Route") ? 0 : 1;
                                
                                // Get source with validation - keep asking until valid
                                string src;
                                dijkstraSourceNode = -1;
                                while (dijkstraSourceNode == -1) {
                                    cout << "Enter source port: ";
                                    cin >> src;
                                    Vector<int> keys = portMap.getKeys();
                                    for (int ki = 0; ki < keys.size(); ki++) {
                                        if (portMap.at(keys[ki]) == src) {
                                            dijkstraSourceNode = keys[ki];
                                            break;
                                        }
                                    }
                                    if (dijkstraSourceNode == -1) {
                                        cout << "Invalid source port. Please try again." << endl;
                                    }
                                }
                                
                                // Get destination with validation - keep asking until valid
                                string dest;
                                dijkstraTargetNode = -1;
                                while (dijkstraTargetNode == -1) {
                                    cout << "Enter destination port: ";
                                    cin >> dest;
                                    Vector<int> keys = portMap.getKeys();
                                    for (int ki = 0; ki < keys.size(); ki++) {
                                        if (portMap.at(keys[ki]) == dest) {
                                            dijkstraTargetNode = keys[ki];
                                            break;
                                        }
                                    }
                                    if (dijkstraTargetNode == -1) {
                                        cout << "Invalid destination port. Please try again." << endl;
                                    }
                                }
                                
                                // Initialize Dijkstra animation
                                dijkstraAnimating = true;
                                dijkstraShowingPath = false;
                                dijkstraStep = 0;
                                dijkstraClock.restart();
                                
                                // Initialize arrays
                                dijkstraVisited.clear();
                                dijkstraVisited.setSize(g.V);
                                dijkstraDist.clear();
                                dijkstraDist.setSize(g.V);
                                dijkstraParent.clear();
                                dijkstraParent.setSize(g.V);
                                
                                for (int i = 0; i < g.V; i++) {
                                    dijkstraVisited[i] = false;
                                    dijkstraDist[i] = 1000000000;
                                    dijkstraParent[i] = -1;
                                }
                                dijkstraDist[dijkstraSourceNode] = 0;
                                dijkstraCurrentNode = -1;
                                dijkstraPath.clear();
                                
                                // Hide all routes first - they'll be shown as we explore
                                for (int i = 0; i < g.V; i++)
                                    for (auto& e : g.adj[i])
                                        e.visible = false;
                            }
                            // --- Build Multi-leg Route (Interactive Mode) ---
                            if (labels[selectedIndex] == "Build Multi-leg Route") {
                                // Get source with validation - keep asking until valid
                                string src;
                                multiLegSourcePort = -1;
                                while (multiLegSourcePort == -1) {
                                    cout << "Enter source port: ";
                                    cin >> src;
                                    Vector<int> keys = portMap.getKeys();
                                    for (int ki = 0; ki < keys.size(); ki++) {
                                        if (portMap.at(keys[ki]) == src) {
                                            multiLegSourcePort = keys[ki];
                                            break;
                                        }
                                    }
                                    if (multiLegSourcePort == -1) {
                                        cout << "Invalid source port. Please try again." << endl;
                                    }
                                }
                                
                                // Get destination with validation - keep asking until valid
                                string dest;
                                multiLegDestPort = -1;
                                while (multiLegDestPort == -1) {
                                    cout << "Enter destination port: ";
                                    cin >> dest;
                                    Vector<int> keys = portMap.getKeys();
                                    for (int ki = 0; ki < keys.size(); ki++) {
                                        if (portMap.at(keys[ki]) == dest) {
                                            multiLegDestPort = keys[ki];
                                            break;
                                        }
                                    }
                                    if (multiLegDestPort == -1) {
                                        cout << "Invalid destination port. Please try again." << endl;
                                    }
                                }
                                
                                // First find all valid paths using existing function
                                allValidPaths = viewConnectingRoutes(&g, src, dest, portMap);
                                
                                if (allValidPaths.size() > 0) {
                                    multiLegMode = true;
                                    multiLegCurrentPort = multiLegSourcePort;
                                    multiLegPath.clear();
                                    multiLegPath.push_back(multiLegSourcePort);
                                    
                                    // Hide all routes first
                                    for (int i = 0; i < g.V; i++)
                                        for (auto& e : g.adj[i])
                                            e.visible = false;
                                    
                                    // Show only edges from source that are on valid paths
                                    for (auto& e : g.adj[multiLegSourcePort]) {
                                        // Check if this edge is first edge of any valid path
                                        for (auto& path : allValidPaths) {
                                            if (path.size() >= 2 && path[0] == multiLegSourcePort && path[1] == e.to) {
                                                e.visible = true;
                                                break;
                                            }
                                        }
                                    }
                                } else {
                                    cout << "No routes found between " << src << " and " << dest << endl;
                                }
                            }
                            // --- Filter by Company ---
                            if (labels[selectedIndex] == "Filter by Company") {
                                showCompanyFilter = !showCompanyFilter;
                                if (!showCompanyFilter) {
                                    // Reset filter - show all routes
                                    filterState.selectedCompany = "";
                                    filterState.filterActive = false;
                                    for (int i = 0; i < g.V; i++) {
                                        for (auto& e : g.adj[i]) {
                                            e.visible = false;
                                        }
                                    }
                                }
                            }
                            // --- Toggle Legend ---
                            if (labels[selectedIndex] == "Toggle Legend") {
                                filterState.showLegend = !filterState.showLegend;
                            }
                        }
                        // --- M Key: Toggle Multi-leg Panel ---
                        if (event.key.code == sf::Keyboard::M) {
                            filterState.showMultiLeg = !filterState.showMultiLeg;
                        }
                    }
                }
                // Company filter navigation is now handled above in the main navigation block
                // --- Multi-leg mode ESC cancel ---
                if (multiLegMode && event.key.code == sf::Keyboard::Escape) {
                    multiLegMode = false;
                    multiLegPath.clear();
                    for (int i = 0; i < g.V; i++)
                        for (auto& e : g.adj[i])
                            e.visible = false;
                }
            }
            else if (event.type == sf::Event::MouseWheelScrolled)
            {
                if (event.mouseWheelScroll.delta > 0) 
                {
                    mapView.zoom(0.9f);
                    zoomFactor *= 0.9f;
                }
                else if (zoomFactor < 1.f) {
                    mapView.zoom(1.1f);
                    zoomFactor *= 1.1f;
                    if (zoomFactor > 1.f) {
                        mapView = originalMapView;
                        zoomFactor = 1.f;
                    }
                }
            }
        }

        // --- Update Ship Animation ---
        if (animating && animPath.size() >= 2) {
            float deltaTime = animClock.restart().asSeconds();
            shipAnim.update(deltaTime);
            // Just finished moving to a port - start docking
            if (!shipAnim.active && !shipAnim.docking && shipAnim.progress >= 1.0f && !shipAnim.readyForNextLeg && !shipAnim.reachedFinalDest) {
                shipAnim.startDocking();
                
                // --- Ship Queue: Ship arrives at port - use PortDock addShipToQueue ---
                int portIdx = animPath[animLegIndex + 1];
                Ship arrivingShip(animLegIndex + 1, "Ship_" + to_string(animLegIndex + 1), 
                                  shipAnim.company, shipAnim.arrivalTime, shipAnim.departureTime, shipAnim.cost);
                portDocks[portIdx].addShipToQueue(arrivingShip);
                
                // Play dock sound if the NEXT leg has layover (shown in info panel)
                // When we dock at port B after leg A→B (index 0), check leg B→C (index 1)
                int nextLegIdx = animLegIndex + 1;
                if (nextLegIdx < (int)animPath.size() - 1 && currentMultiLegRoute != nullptr) {
                    RouteLeg* nextLeg = currentMultiLegRoute;
                    // Traverse to the next leg (nextLegIdx iterations)
                    for (int i = 0; i < nextLegIdx && nextLeg != nullptr; i++) {
                        nextLeg = nextLeg->next;
                    }
                    if (nextLeg != nullptr && nextLeg->layoverMinutes > 0) {
                        sounds.playDock();
                    }
                }
            }
            
            // Docking complete - move to next leg or show destination message
            if (shipAnim.readyForNextLeg) {
                shipAnim.readyForNextLeg = false;
                animLegIndex++;
                
                // --- Ship Queue: Ship departs (only if NOT final destination) - use PortDock removeShipFromQueue ---
                if (animLegIndex < animPath.size() - 1) {
                    int portIdx = animPath[animLegIndex];
                    portDocks[portIdx].removeShipFromQueue(shipAnim.company);


                    // Find the corresponding RouteLeg for this leg
                    RouteLeg* currentLeg = currentMultiLegRoute;
                    for (int i = 0; i < animLegIndex && currentLeg != nullptr; i++) {
                        currentLeg = currentLeg->next;
                    }
                    
                    int fromPort = animPath[animLegIndex];
                    int toPort = animPath[animLegIndex + 1];
                    
                    if (currentLeg != nullptr) {
                        
                        shipAnim.start(portPos[fromPort].x, portPos[fromPort].y,
                                      portPos[toPort].x, portPos[toPort].y, currentLeg->company);
                        shipAnim.shipColor = getCompanyColor(currentLeg->company);
                        shipAnim.setRouteInfo(currentLeg->sourcePort, currentLeg->destPort,
                            currentLeg->departureTime, currentLeg->arrivalTime,
                            currentLeg->cost, currentLeg->layoverMinutes, currentLeg->portCharge);
                    } else {
                        // Fallback
                        string company = "";
                        for (auto& e : g.adj[fromPort]) {
                            if (e.to == toPort) {
                                company = e.shippingCompany;
                                shipAnim.start(portPos[fromPort].x, portPos[fromPort].y,
                                              portPos[toPort].x, portPos[toPort].y, company);
                                shipAnim.shipColor = getCompanyColor(company);
                                shipAnim.setRouteInfo(portMap.at(fromPort), portMap.at(toPort),
                                    e.departureTime, e.arrivalTime, e.fuelCost);
                                break;
                            }
                        }
                    }
                } else {
                    // Reached final destination - show message
                    shipAnim.reachedFinalDest = true;
                    filterState.showMultiLeg = true;
                    sounds.playSuccess();  // Play success fanfare
                }
            }
        }

        // --- Update Dijkstra Animation ---
        if (dijkstraAnimating) {
            float elapsed = dijkstraClock.getElapsedTime().asSeconds();
            
            if (elapsed >= dijkstraStepDelay) {
                dijkstraClock.restart();
                
                if (!dijkstraShowingPath) {
                    // Hide the previously highlighted edge (if any)
                    if (dijkstraCurrentEdge != nullptr) {
                        // Only hide if it's not a selected path edge
                        bool isPathEdge = (dijkstraParent[dijkstraCurrentEdge->to] == dijkstraCurrentNode);
                        if (!isPathEdge) {
                            dijkstraCurrentEdge->visible = false;
                        }
                        dijkstraCurrentEdge = nullptr;
                    }
                    
                    if (!dijkstraEvaluatingEdges) {
                        // Phase 1: Pick the next unvisited node with minimum distance
                        int minDist = 1000000000;
                        int minNode = -1;
                        for (int i = 0; i < g.V; i++) {
                            if (!dijkstraVisited[i] && dijkstraDist[i] < minDist) {
                                minDist = dijkstraDist[i];
                                minNode = i;
                            }
                        }
                        
                        if (minNode == -1 || minNode == dijkstraTargetNode) {
                            // Algorithm complete - show final path
                            dijkstraShowingPath = true;
                            dijkstraCurrentNode = dijkstraTargetNode;
                            
                            // Build final path
                            dijkstraPath.clear();
                            int curr = dijkstraTargetNode;
                            while (curr != -1) {
                                dijkstraPath.push_back(curr);
                                curr = dijkstraParent[curr];
                            }
                            
                            // Hide all edges first
                            for (int i = 0; i < g.V; i++)
                                for (auto& e : g.adj[i])
                                    e.visible = false;
                            
                            // Make only path edges visible
                            for (int i = dijkstraPath.size() - 1; i > 0; i--) {
                                int u = dijkstraPath[i];
                                int v = dijkstraPath[i - 1];
                                for (auto& e : g.adj[u])
                                    if (e.to == v) e.visible = true;
                            }
                            
                            // Create linked list for multi-leg panel
                            Vector<int> orderedPath;
                            for (int i = dijkstraPath.size() - 1; i >= 0; i--)
                                orderedPath.push_back(dijkstraPath[i]);
                            currentMultiLegRoute = createRouteLinkedList(orderedPath, &g, portMap);
                            
                        } else {
                            // Visit this node - start edge-by-edge evaluation
                            dijkstraCurrentNode = minNode;
                            dijkstraVisited[minNode] = true;
                            dijkstraEdgeIndex = 0;
                            dijkstraEvaluatingEdges = true;
                        }
                    } else {
                        // Phase 2: Evaluate edges one by one
                        if (dijkstraEdgeIndex < g.adj[dijkstraCurrentNode].size()) {
                            Route& e = g.adj[dijkstraCurrentNode][dijkstraEdgeIndex];
                            
                            // Highlight current edge being evaluated
                            e.visible = true;
                            dijkstraCurrentEdge = &e;
                            
                            // Update distance if shorter path found
                            int weight = (dijkstraMode == 0) ? e.fuelCost : e.fuelCost;
                            if (!dijkstraVisited[e.to] && dijkstraDist[dijkstraCurrentNode] + weight < dijkstraDist[e.to]) {
                                dijkstraDist[e.to] = dijkstraDist[dijkstraCurrentNode] + weight;
                                dijkstraParent[e.to] = dijkstraCurrentNode;
                                // This edge becomes part of the tentative path - keep it visible
                            }
                            
                            dijkstraEdgeIndex++;
                        } else {
                            // Done evaluating all edges of this node
                            dijkstraEvaluatingEdges = false;
                            // Hide non-path edges from this node
                            for (auto& e : g.adj[dijkstraCurrentNode]) {
                                if (dijkstraParent[e.to] != dijkstraCurrentNode) {
                                    e.visible = false;
                                }
                            }
                        }
                    }
                } else {
                    // Showing path complete - wait for user input (Enter to simulate, ESC to cancel)
                    dijkstraAnimating = false;
                    dijkstraPathReady = true;
                    filterState.showMultiLeg = true;
                    sounds.playRoute();  // Play route sound when path is found
                }
            }
        }

        window.clear(sf::Color::White);
        window.setView(mapView);


        sf::RectangleShape graphArea(sf::Vector2f(1000, 600));
        graphArea.setFillColor(sf::Color(200, 200, 200));
        graphArea.setPosition(0, 0);
        window.draw(graphArea);

        window.draw(bgSprite);

        sf::Vector2f worldPos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

        Route* hoveredRoute = nullptr; 
        int hoveredFrom = -1;         

        for (int i = 0; i < g.V && i < (int)portPos.size(); i++)
        {
            for (auto& route : g.adj[i])
            {
                if (!route.visible) continue;
                
                if (route.to >= 0 && route.to < (int)portPos.size())
                {
                    // Check if this edge is part of the multi-leg path being built
                    bool isPathEdge = false;
                    if (multiLegMode && multiLegPath.size() > 1) {
                        for (int pi = 0; pi < multiLegPath.size() - 1; pi++) {
                            if (i == multiLegPath[pi] && route.to == multiLegPath[pi + 1]) {
                                isPathEdge = true;
                                break;
                            }
                        }
                    }
                    
                    // Apply company filter - skip routes not matching selected company
                    // BUT always show path edges and don't filter in multi-leg mode
                    if (!multiLegMode && !isPathEdge && filterState.filterActive && 
                        filterState.selectedCompany != "" &&
                        route.shippingCompany != filterState.selectedCompany) {
                        continue;
                    }
                    
                    // Use gray for path edges during multi-leg build, otherwise company color
                    sf::Color edgeColor;
                    if (isPathEdge) {
                        edgeColor = sf::Color(128, 128, 128); // Gray for path
                    } else {
                        edgeColor = getCompanyColor(route.shippingCompany);
                    }
                    
                    // Highlight on hover
                    if (isMouseNearLine(portPos[i], portPos[route.to], worldPos, 1.f))
                    {
                        edgeColor = sf::Color::White;
                        hoveredRoute = &route; 
                        hoveredFrom = i;       
                    }
                    drawArrow(window, portPos[i], portPos[route.to], edgeColor);
                }
            }
        }
        
        // Draw ports with fading based on filter
        for (size_t i = 0; i < portPos.size(); i++)
        {
            // Check if port has routes matching filter
            // A port is visible if it's source OR destination of a matching route
            // Skip filter check during multi-leg mode or animation
            bool hasMatchingRoutes = true;
            if (filterState.filterActive && !multiLegMode && !animating) {
                hasMatchingRoutes = false;
                // Check outgoing routes
                for (auto& route : g.adj[i]) {
                    if (route.shippingCompany == filterState.selectedCompany) {
                        hasMatchingRoutes = true;
                        break;
                    }
                }
                // Also check incoming routes (if this port is destination of matching edge)
                if (!hasMatchingRoutes) {
                    for (int j = 0; j < g.V; j++) {
                        for (auto& route : g.adj[j]) {
                            if (route.to == (int)i && route.shippingCompany == filterState.selectedCompany) {
                                hasMatchingRoutes = true;
                                break;
                            }
                        }
                        if (hasMatchingRoutes) break;
                    }
                }
            }
            
            // In multi-leg mode: check if port is useful (has visible route or is in path)
            bool portIsUseful = true;
            if (multiLegMode) {
                portIsUseful = false;
                
                // Check if port is in current path
                for (int p : multiLegPath) {
                    if (p == (int)i) { portIsUseful = true; break; }
                }
                
                // Check if port is destination
                if ((int)i == multiLegDestPort) portIsUseful = true;
                
                // Check if port has visible outgoing or incoming routes
                if (!portIsUseful) {
                    for (auto& route : g.adj[i]) {
                        if (route.visible) { portIsUseful = true; break; }
                    }
                }
                if (!portIsUseful) {
                    // Check if any route points TO this port
                    for (int j = 0; j < g.V; j++) {
                        for (auto& route : g.adj[j]) {
                            if (route.visible && route.to == (int)i) { portIsUseful = true; break; }
                        }
                        if (portIsUseful) break;
                    }
                }
            }
            
            // Skip drawing useless ports in multi-leg mode
            if (multiLegMode && !portIsUseful) continue;
            
            // Set port color
            if (dijkstraAnimating) {
                // Dijkstra animation-specific coloring
                if ((int)i == dijkstraCurrentNode) {
                    // Current node being evaluated - bright cyan
                    port.setFillColor(sf::Color(0, 255, 255));
                } else if ((int)i == dijkstraSourceNode) {
                    // Source node - yellow
                    port.setFillColor(sf::Color(255, 255, 0));
                } else if ((int)i == dijkstraTargetNode) {
                    // Target node - bright red/orange
                    port.setFillColor(sf::Color(255, 100, 0));
                } else if (dijkstraVisited.size() > i && dijkstraVisited[i]) {
                    // Visited nodes - green tint
                    port.setFillColor(sf::Color(100, 200, 100));
                } else {
                    // Unvisited nodes - faded
                    port.setFillColor(sf::Color(100, 100, 100, 100));
                }
            } else if (multiLegMode && (int)i == multiLegDestPort) {
                // Highlight destination in bright green
                port.setFillColor(sf::Color(0, 255, 0));
            } else if (multiLegMode && (int)i == multiLegSourcePort) {
                // Highlight source in yellow
                port.setFillColor(sf::Color(255, 255, 0));
            } else if (hasMatchingRoutes) {
                port.setFillColor(sf::Color(255, 0, 255));
            } else {
                port.setFillColor(sf::Color(100, 100, 100, 100)); // Faded
            }
            
            port.setPosition(portPos[i]);
            window.draw(port);
            
            // Port label with fading - match port color fading
            label.setString(ports[i].name);
            label.setPosition(ports[i].x + 8, ports[i].y + 60.0f);
            
            // Match label color to port fading state
            if (dijkstraAnimating) {
                if ((int)i == dijkstraCurrentNode) {
                    label.setFillColor(sf::Color(0, 255, 255));
                } else if ((int)i == dijkstraSourceNode) {
                    label.setFillColor(sf::Color(255, 255, 0));
                } else if ((int)i == dijkstraTargetNode) {
                    label.setFillColor(sf::Color(255, 100, 0));
                } else if (dijkstraVisited.size() > i && dijkstraVisited[i]) {
                    label.setFillColor(sf::Color(150, 220, 150));
                } else {
                    label.setFillColor(sf::Color(100, 100, 100, 100));  // Faded label
                }
            } else if (multiLegMode && ((int)i == multiLegDestPort || (int)i == multiLegSourcePort)) {
                label.setFillColor(sf::Color::Yellow);
            } else if (hasMatchingRoutes) {
                label.setFillColor(sf::Color::White);
            } else {
                label.setFillColor(sf::Color(100, 100, 100, 100));  // Faded label
            }
            window.draw(label);
            
            // Draw queue info at ports (dashed circles for waiting ships)
            if (filterState.showQueueInfo) {
                drawPortQueueInfo(window, font, ports[i], portPos[i]);
            }
        }

        // --- Draw Animated Ship ---
        if (animating && (shipAnim.active || shipAnim.docking)) {
            drawAnimatedShip(window, shipAnim, shipAnim.shipColor);
            
            // Draw docking tooltip when paused at port
            if (shipAnim.docking) {
                drawDockingTooltip(window, font, shipAnim);
                
                // First ensure ALL path edges are visible
                for (int pi = 0; pi < animPath.size() - 1; pi++) {
                    int u = animPath[pi];
                    int v = animPath[pi + 1];
                    for (auto& e : g.adj[u]) {
                        if (e.to == v) {
                            e.visible = true;
                            break;
                        }
                    }
                }
                
                // Draw dotted line for NEXT route leg (from current destination to next destination)
                // Only hide the solid line that will be replaced by dotted line
                if (animLegIndex + 2 < animPath.size()) {
                    int nextFrom = animPath[animLegIndex + 1];  // Current destination (where we're docking)
                    int nextTo = animPath[animLegIndex + 2];    // Next destination
                    
                    // Hide ONLY the solid line being replaced by dotted line
                    for (auto& e : g.adj[nextFrom]) {
                        if (e.to == nextTo) {
                            e.visible = false;
                            break;
                        }
                    }
                    
                    sf::Vector2f from(portPos[nextFrom].x, portPos[nextFrom].y);
                    sf::Vector2f to(portPos[nextTo].x, portPos[nextTo].y);
                    drawDashedLine(window, from, to, sf::Color(255, 215, 0, 180), 8.f, 6.f);
                }
            } else if (shipAnim.active) {
                // Ship is moving - ensure ALL path edges are visible
                for (int pi = 0; pi < animPath.size() - 1; pi++) {
                    int u = animPath[pi];
                    int v = animPath[pi + 1];
                    for (auto& e : g.adj[u]) {
                        if (e.to == v) {
                            e.visible = true;
                            break;
                        }
                    }
                }
            }
        }
        
        // --- Draw Destination Reached Message (Top-Left with Journey Details) ---
        if (animating && shipAnim.reachedFinalDest) {
            // Draw ship at destination
            drawAnimatedShip(window, shipAnim, shipAnim.shipColor);
            
            window.setView(window.getDefaultView());
            
            // Solid box at top-left corner
            sf::RectangleShape backdrop(sf::Vector2f(320, 210));
            backdrop.setFillColor(sf::Color(15, 35, 55, 255));  // Solid dark blue
            backdrop.setOutlineColor(sf::Color(0, 200, 255));
            backdrop.setOutlineThickness(3);
            backdrop.setPosition(15, 15);
            window.draw(backdrop);
            
            float yPos = 25;
            
            // Main message
            sf::Text destMsg;
            destMsg.setFont(font);
            destMsg.setString("Destination Reached!");
            destMsg.setCharacterSize(22);
            destMsg.setFillColor(sf::Color(0, 255, 150));
            destMsg.setStyle(sf::Text::Bold);
            destMsg.setPosition(25, yPos);
            window.draw(destMsg);
            yPos += 32;
            
            // Journey route with word wrapping
            string routeStr = "";
            for (int i = 0; i < animPath.size(); i++) {
                routeStr += portMap.at(animPath[i]);
                if (i < animPath.size() - 1) routeStr += " -> ";
            }
            
            // Word wrap the route string to fit within the box
            float maxRouteWidth = 290.f;  // Box width (320) - padding
            sf::Text measureText("", font, 12);
            string wrappedRoute = "";
            string currentRouteLine = "";
            
            size_t pos = 0;
            size_t prevPos = 0;
            while ((pos = routeStr.find(" -> ", prevPos)) != string::npos) {
                string segment = routeStr.substr(prevPos, pos - prevPos + 4);  // Include " -> "
                measureText.setString("Route: " + currentRouteLine + segment);
                if (measureText.getLocalBounds().width > maxRouteWidth && !currentRouteLine.empty()) {
                    wrappedRoute += currentRouteLine + "\n";
                    currentRouteLine = segment;
                } else {
                    currentRouteLine += segment;
                }
                prevPos = pos + 4;
            }
            // Add remaining part
            string remainingRoute = routeStr.substr(prevPos);
            measureText.setString("Route: " + currentRouteLine + remainingRoute);
            if (measureText.getLocalBounds().width > maxRouteWidth && !currentRouteLine.empty()) {
                wrappedRoute += currentRouteLine + "\n";
                wrappedRoute += remainingRoute;
            } else {
                wrappedRoute += currentRouteLine + remainingRoute;
            }
            
            sf::Text routeInfo;
            routeInfo.setFont(font);
            routeInfo.setString("Route: " + wrappedRoute);
            routeInfo.setCharacterSize(12);
            routeInfo.setFillColor(sf::Color(200, 200, 200));
            routeInfo.setPosition(25, yPos);
            window.draw(routeInfo);
            
            // Adjust yPos based on number of lines
            int numLines = 1;
            for (char c : wrappedRoute) if (c == '\n') numLines++;
            yPos += 12 + numLines * 14;  // Base + line height * num lines
            
            // Get journey time from first and last leg
            string journeyStartTime = "";
            string journeyEndTime = shipAnim.arrivalTime;  // Final arrival
            if (currentMultiLegRoute != nullptr) {
                journeyStartTime = currentMultiLegRoute->departureTime;  // First departure
            }
            
            // Time info - show journey start to journey end
            sf::Text timeInfo;
            timeInfo.setFont(font);
            timeInfo.setString("Departed: " + journeyStartTime + " | Arrived: " + journeyEndTime);
            timeInfo.setCharacterSize(14);
            timeInfo.setFillColor(sf::Color::White);
            timeInfo.setPosition(25, yPos);
            window.draw(timeInfo);
            yPos += 22;
            
            // Calculate totals from RouteLeg linked list
            // Note: layoverMinutes is calculated for each leg EXCEPT the last one
            // (since layover is the wait time before the NEXT leg, final port has no layover)
            int totalFuelCost = 0;
            int totalPortCharges = 0;
            int totalLayoverMinutes = 0;
            RouteLeg* leg = currentMultiLegRoute;
            while (leg != nullptr) {
                totalFuelCost += leg->cost;
                totalPortCharges += leg->portCharge;
                // Add layover (already correctly calculated - only for intermediate stops)
                totalLayoverMinutes += leg->layoverMinutes;
                leg = leg->next;
            }
            
            // Fuel Cost
            sf::Text fuelInfo;
            fuelInfo.setFont(font);
            fuelInfo.setString("Fuel Cost: $" + to_string(totalFuelCost));
            fuelInfo.setCharacterSize(12);
            fuelInfo.setFillColor(sf::Color::White);
            fuelInfo.setPosition(25, yPos);
            window.draw(fuelInfo);
            yPos += 18;
            
            // Total Layover Time (if any)
            if (totalLayoverMinutes > 0) {
                int layoverHrs = totalLayoverMinutes / 60;
                int layoverMins = totalLayoverMinutes % 60;
                sf::Text layoverInfo;
                layoverInfo.setFont(font);
                layoverInfo.setString("Total Layover: " + to_string(layoverHrs) + "h " + to_string(layoverMins) + "m");
                layoverInfo.setCharacterSize(12);
                layoverInfo.setFillColor(sf::Color(255, 200, 100));  // Warm orange color
                layoverInfo.setPosition(25, yPos);
                window.draw(layoverInfo);
                yPos += 18;
            }
            
            // Port Charges (if any)
            if (totalPortCharges > 0) {
                sf::Text chargesInfo;
                chargesInfo.setFont(font);
                chargesInfo.setString("Port Charges: $" + to_string(totalPortCharges));
                chargesInfo.setCharacterSize(12);
                chargesInfo.setFillColor(sf::Color(255, 100, 100));
                chargesInfo.setPosition(25, yPos);
                window.draw(chargesInfo);
                yPos += 18;
            }
            
            // Grand Total
            sf::Text totalInfo;
            totalInfo.setFont(font);
            totalInfo.setString("TOTAL: $" + to_string(totalFuelCost + totalPortCharges));
            totalInfo.setCharacterSize(14);
            totalInfo.setFillColor(sf::Color(255, 215, 0));
            totalInfo.setStyle(sf::Text::Bold);
            totalInfo.setPosition(25, yPos);
            window.draw(totalInfo);
            yPos += 22;
            
            // Company info
            sf::Text compInfo;
            compInfo.setFont(font);
            compInfo.setString("Company: " + shipAnim.company);
            compInfo.setCharacterSize(12);
            compInfo.setFillColor(getCompanyColor(shipAnim.company));
            compInfo.setPosition(25, yPos);
            window.draw(compInfo);
            yPos += 22;
            
            // Dismiss instruction
            sf::Text dismissMsg;
            dismissMsg.setFont(font);
            dismissMsg.setString("Press D to dismiss");
            dismissMsg.setCharacterSize(12);
            dismissMsg.setFillColor(sf::Color(140, 140, 140));
            dismissMsg.setPosition(25, yPos);
            window.draw(dismissMsg);
            
            window.setView(mapView);
        }

        // Hover tooltip with company color border
        if (hoveredRoute != nullptr && hoveredFrom != -1)
        {
            sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

            sf::Vector2f boxSize(230, 140);

            sf::RectangleShape shadow(boxSize);
            shadow.setFillColor(sf::Color(0, 0, 0, 150));
            shadow.setPosition(mousePos.x + 18, mousePos.y + 18); 
            window.draw(shadow);

            sf::RectangleShape infoBox(boxSize);
            infoBox.setFillColor(sf::Color(30, 30, 30, 255));
            infoBox.setOutlineColor(getCompanyColor(hoveredRoute->shippingCompany));
            infoBox.setOutlineThickness(3);
            infoBox.setPosition(mousePos.x + 15, mousePos.y + 15);
            window.draw(infoBox);
            sf::Text edgeInfo("", font, 12);
            edgeInfo.setFillColor(sf::Color::White);
            std::stringstream ss;
            ss << "From: " << ports[hoveredFrom].name << "\n";
            ss << "To: " << ports[hoveredRoute->to].name << "\n";
            ss << "Cost: $" << hoveredRoute->fuelCost << "\n";
            ss << "Departure: " << hoveredRoute->departureTime << " " << hoveredRoute->departureDate << "\n";
            ss << "Arrival: " << hoveredRoute->arrivalTime << "\n";
            ss << "Company: " << hoveredRoute->shippingCompany;

            edgeInfo.setString(ss.str());
            edgeInfo.setPosition(infoBox.getPosition().x + 10, infoBox.getPosition().y + 10);
            window.draw(edgeInfo);
        }

        // --- Draw Company Filter Dropdown (Top-Left of Map, Fixed Position) ---
        if (showCompanyFilter) {
            // Use a fixed view for UI overlay (not affected by zoom/pan)
            sf::View overlayView(sf::FloatRect(0.f, 0.f, 1000.f, 600.f));
            overlayView.setViewport(sf::FloatRect(0.f, 0.f, 1000.f / 1340.f, 1.f));
            window.setView(overlayView);
            
            float panelWidth = 130.f;
            float panelHeight = 22.f + companyList.size() * 18.f;
            float panelX = 10.f;
            float panelY = 10.f;
            
            // Modern translucent panel
            sf::RectangleShape filterPanel(sf::Vector2f(panelWidth, panelHeight));
            filterPanel.setFillColor(sf::Color(15, 15, 25, 230));
            filterPanel.setOutlineColor(sf::Color(100, 180, 255, 200));
            filterPanel.setOutlineThickness(1);
            filterPanel.setPosition(panelX, panelY);
            window.draw(filterPanel);
            
            // Draw company options
            float optY = panelY + 6;
            for (int i = 0; i < companyList.size(); i++) {
                // Highlight selected
                if (i == companyFilterIndex) {
                    sf::RectangleShape hl(sf::Vector2f(panelWidth - 6, 16));
                    hl.setFillColor(sf::Color(60, 100, 150, 180));
                    hl.setPosition(panelX + 3, optY - 1);
                    window.draw(hl);
                }
                
                // Color dot
                sf::CircleShape dot(4);
                dot.setFillColor(companyList[i] == "All" ? sf::Color(180, 180, 180) : getCompanyColor(companyList[i]));
                dot.setPosition(panelX + 6, optY + 3);
                window.draw(dot);
                
                // Name
                sf::Text opt(companyList[i], font, 9);
                opt.setFillColor(i == companyFilterIndex ? sf::Color(255, 255, 150) : sf::Color(220, 220, 220));
                opt.setPosition(panelX + 18, optY);
                window.draw(opt);
                
                // Active indicator
                if (companyList[i] == filterState.selectedCompany || 
                   (companyList[i] == "All" && filterState.selectedCompany.empty())) {
                    sf::CircleShape active(2);
                    active.setFillColor(sf::Color(100, 255, 100));
                    active.setPosition(panelX + panelWidth - 10, optY + 5);
                    window.draw(active);
                }
                
                optY += 17;
            }
            
            // Restore mapView for any subsequent drawing
            window.setView(mapView);
        }

        window.setView(menuView);
        window.draw(menuPanel);
        window.draw(menuTitle);
        for (auto& btn : buttons) {
            window.draw(btn.rect);
            window.draw(btn.text);
        }
        if (zoomFactor >= 0.99f) {
            window.draw(title);
        }
        
        
        // --- Draw Legend Panel ---
        if (filterState.showLegend) {
            drawLegendPanel(window, font, 10, 400);
        }
        
        // --- Draw Horizontal Multi-leg Panel at Bottom ---
        // Only show when not animating, or when explicitly requested
        if (filterState.showMultiLeg && currentMultiLegRoute != nullptr && !animating) {
            float panelHeight = 70.f;
            float panelY = 700 - panelHeight;  // Bottom of screen
            drawHorizontalMultiLegPanel(window, font, currentMultiLegRoute, panelY, 1080, panelHeight);
        }
        
        // --- Draw Multi-leg Confirmation Panel ---
        if (multiLegConfirmation && multiLegPath.size() > 1) {
            // Compact panel dimensions (smaller, solid, modern)
            float panelWidth = 320.f;
            float panelHeight = 130.f;
            float panelX = (1340 - panelWidth) / 2;
            float panelY = (600 - panelHeight) / 2;
            
            // Solid background panel
            sf::RectangleShape confirmPanel(sf::Vector2f(panelWidth, panelHeight));
            confirmPanel.setFillColor(sf::Color(25, 25, 35, 255));  // Solid dark
            confirmPanel.setOutlineColor(sf::Color(80, 180, 220));
            confirmPanel.setOutlineThickness(2);
            confirmPanel.setPosition(panelX, panelY);
            window.draw(confirmPanel);
            
            // Build the cities string with word wrapping
            string citiesStr = "";
            for (int i = 0; i < multiLegPath.size(); i++) {
                citiesStr += portMap.at(multiLegPath[i]);
                if (i < multiLegPath.size() - 1) citiesStr += " > ";
            }
            
            // Word wrap the path string to fit within panel
            float maxTextWidth = panelWidth - 20.f;  // 10px padding on each side
            int fontSize = 11;
            string wrappedStr = "";
            string currentLine = "";
            sf::Text measureText("", font, fontSize);
            
            // Split by " > " and wrap
            size_t pos = 0;
            size_t prevPos = 0;
            while ((pos = citiesStr.find(" > ", prevPos)) != string::npos) {
                string segment = citiesStr.substr(prevPos, pos - prevPos + 3);  // Include " > "
                measureText.setString(currentLine + segment);
                if (measureText.getLocalBounds().width > maxTextWidth && !currentLine.empty()) {
                    wrappedStr += currentLine + "\n";
                    currentLine = segment;
                } else {
                    currentLine += segment;
                }
                prevPos = pos + 3;
            }
            // Add remaining part
            string remaining = citiesStr.substr(prevPos);
            measureText.setString(currentLine + remaining);
            if (measureText.getLocalBounds().width > maxTextWidth && !currentLine.empty()) {
                wrappedStr += currentLine + "\n";
                wrappedStr += remaining;
            } else {
                wrappedStr += currentLine + remaining;
            }
            
            // Cities display (wrapped)
            sf::Text citiesText(wrappedStr, font, fontSize);
            citiesText.setFillColor(sf::Color(255, 215, 0));
            citiesText.setPosition(panelX + 10, panelY + 10);
            window.draw(citiesText);
            
            // Compact buttons - position from bottom of panel
            float buttonY = panelY + panelHeight - 50;
            float buttonWidth = 70.f;
            float buttonHeight = 26.f;
            float buttonGap = 20.f;
            float totalButtonsWidth = 2 * buttonWidth + buttonGap;
            float buttonStartX = panelX + (panelWidth - totalButtonsWidth) / 2;
            
            // Book Button (compact)
            sf::RectangleShape bookBtn(sf::Vector2f(buttonWidth, buttonHeight));
            bookBtn.setPosition(buttonStartX, buttonY);
            if (confirmSelection == 0) {
                bookBtn.setFillColor(sf::Color(30, 130, 90));
                bookBtn.setOutlineColor(sf::Color(100, 255, 180));
                bookBtn.setOutlineThickness(2);
            } else {
                bookBtn.setFillColor(sf::Color(50, 60, 55));
                bookBtn.setOutlineThickness(0);
            }
            window.draw(bookBtn);
            
            sf::Text bookText("Book", font, 11);
            bookText.setFillColor(sf::Color::White);
            bookText.setPosition(buttonStartX + (buttonWidth - bookText.getLocalBounds().width) / 2, buttonY + 6);
            window.draw(bookText);
            
            // Cancel Button (compact)
            sf::RectangleShape cancelBtn(sf::Vector2f(buttonWidth, buttonHeight));
            cancelBtn.setPosition(buttonStartX + buttonWidth + buttonGap, buttonY);
            if (confirmSelection == 1) {
                cancelBtn.setFillColor(sf::Color(130, 50, 50));
                cancelBtn.setOutlineColor(sf::Color(255, 120, 120));
                cancelBtn.setOutlineThickness(2);
            } else {
                cancelBtn.setFillColor(sf::Color(60, 50, 50));
                cancelBtn.setOutlineThickness(0);
            }
            window.draw(cancelBtn);
            
            sf::Text cancelText("Cancel", font, 11);
            cancelText.setFillColor(sf::Color::White);
            cancelText.setPosition(buttonStartX + buttonWidth + buttonGap + (buttonWidth - cancelText.getLocalBounds().width) / 2, buttonY + 6);
            window.draw(cancelText);
            
            // Minimal instructions
            sf::Text instrText("</>  Enter", font, 9);
            instrText.setFillColor(sf::Color(100, 100, 100));
            instrText.setPosition(panelX + (panelWidth - instrText.getLocalBounds().width) / 2, panelY + panelHeight - 15);
            window.draw(instrText);
        }

        window.display();
    }
}

int main()
{
    HashMap portMap;
    int V = 40;
    Graph g(V);
    Vector<Port> ports;
    ports = loadDataFromFile(g,portMap);
    displayMap(g, ports,portMap);
    return 0;
}