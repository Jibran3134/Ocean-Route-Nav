#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <fstream>
#include <sstream>
#include <iostream>
#include "Main_header.h"
using namespace std;

// --- Sound Manager for UI and Game Sounds ---
struct SoundManager {
    sf::SoundBuffer hoverBuffer;
    sf::SoundBuffer clickBuffer;
    sf::SoundBuffer routeBuffer;
    sf::SoundBuffer dockBuffer;
    sf::SoundBuffer successBuffer;
    
    sf::Sound hoverSound;
    sf::Sound clickSound;
    sf::Sound routeSound;
    sf::Sound dockSound;
    sf::Sound successSound;
    
    bool loaded;
    
    SoundManager() {
        loaded = false;
    }
    
    bool load() {
        bool success = true;
        
        if (!hoverBuffer.loadFromFile("hover.wav")) {
            cout << "Warning: Could not load hover.wav" << endl;
            success = false;
        }
        if (!clickBuffer.loadFromFile("click.wav")) {
            cout << "Warning: Could not load click.wav" << endl;
            success = false;
        }
        if (!routeBuffer.loadFromFile("route.wav")) {
            cout << "Warning: Could not load route.wav" << endl;
            success = false;
        }
        if (!dockBuffer.loadFromFile("dock.wav")) {
            cout << "Warning: Could not load dock.wav" << endl;
            success = false;
        }
        if (!successBuffer.loadFromFile("success.wav")) {
            cout << "Warning: Could not load success.wav" << endl;
            success = false;
        }
        
        // Link sounds to buffers
        hoverSound.setBuffer(hoverBuffer);
        clickSound.setBuffer(clickBuffer);
        routeSound.setBuffer(routeBuffer);
        dockSound.setBuffer(dockBuffer);
        successSound.setBuffer(successBuffer);
        
        // Set volumes (adjust as needed)
        hoverSound.setVolume(30.f);   // Subtle hover
        clickSound.setVolume(50.f);   // Medium click
        routeSound.setVolume(60.f);   // Clear route sound
        dockSound.setVolume(70.f);    // Noticeable layover alert
        successSound.setVolume(80.f); // Prominent success
        
        loaded = success;
        return success;
    }
    
    void playHover() {
        if (hoverBuffer.getSampleCount() > 0) {
            hoverSound.play();
        }
    }
    
    void playClick() {
        if (clickBuffer.getSampleCount() > 0) {
            clickSound.play();
        }
    }
    
    void playRoute() {
        if (routeBuffer.getSampleCount() > 0) {
            routeSound.play();
        }
    }
    
    void playDock() {
       
    }
    
    void playSuccess() {
        if (successBuffer.getSampleCount() > 0) {
            successSound.play();
        }
    }
};

struct Port {
    int id;
    string name;
    float x, y;
    bool visible = true;
    sf::CircleShape shape;
    int charge;
   // 5 queues for 5 shipping companies
    Queue<Ship> companyQueues[5];
    string companyNames[5];

    Port() {
        id = 0;
        name = "";
        x = 0.f;
        y = 0.f;
        visible = false;
        charge = 0;
        shape.setRadius(10.f);
        shape.setPosition(x - 10, y - 10);
        shape.setFillColor(sf::Color::Green);
        charge = 100;
        companyNames[0] = "Evergreen";
        companyNames[1] = "Maersk";
        companyNames[2] = "MSC";
        companyNames[3] = "CMA";
        companyNames[4] = "Hapag";
    }
    Port(int a, string b, int ch, float xcoor, float ycoor) {
        id = a;
        name = b;
        x = xcoor;
        y = ycoor;
        charge = ch;
        visible = true;
        shape.setRadius(10.f);
        shape.setPosition(x - 10, y - 10);
        shape.setFillColor(sf::Color::Green);
        companyNames[0] = "Evergreen";
        companyNames[1] = "Maersk";
        companyNames[2] = "MSC";
        companyNames[3] = "CMA";
        companyNames[4] = "Hapag";
    }
    
    // Find queue index for a company
    int getQueueIndex(string company) const {
        for (int i = 0; i < 5; i++) {
            if (companyNames[i] == company) return i;
        }
        return -1;
    }
};

float mapLatToY(float lat) {
    // Map latitude [-90, 90] to Y [60, 640] for window height 700
    // Invert Y so north is up (SFML Y increases downward)
    float margin = 60.0f;
    float height = 580.0f; // 700 - 2*margin
    return margin + height * (90.0f - lat) / 180.0f;
}

float mapLongToX(float lon) {
    // Map longitude [-180, 180] to X [60, 1020] for window width 1080
    float margin = 60.0f;
    float width = 960.0f; // 1080 - 2*margin
    return margin + width * (lon + 180.0f) / 360.0f;
}
struct Button {
    sf::RectangleShape rect;
    sf::Text text;
};

void drawArrow(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to, sf::Color color) {
    float vertexRadius = 5;
    sf::Vector2f dir = to - from;
    float length = sqrt(dir.x * dir.x + dir.y * dir.y);
    dir /= length;
    sf::Vector2f arrowEnd = to - dir * vertexRadius;
    sf::Vertex line[] = {
        sf::Vertex(from, color),
        sf::Vertex(arrowEnd, color)
    };
    window.draw(line, 2, sf::Lines);
    float arrowSize = 10.f;
    float angle = atan2(dir.y, dir.x);
    sf::Vector2f p1 = arrowEnd - sf::Vector2f(arrowSize * cos(angle - 3.14159265358979323846 / 6),
        arrowSize * sin(angle - 3.14159265358979323846 / 6));
    sf::Vector2f p2 = arrowEnd - sf::Vector2f(arrowSize * cos(angle + 3.14159265358979323846 / 6),
        arrowSize * sin(angle + 3.14159265358979323846 / 6));

    sf::Vertex arrowHead[] = {
        sf::Vertex(arrowEnd, color),
        sf::Vertex(p1, color),
        sf::Vertex(arrowEnd, color),
        sf::Vertex(p2, color)
    };
    window.draw(arrowHead, 4, sf::Lines);
}


bool isMouseNearLine(const sf::Vector2f& p1, const sf::Vector2f& p2, const sf::Vector2f& mousePos, float tolerance = 5.f)
{
    sf::Vector2f d = p2 - p1;
    sf::Vector2f f = p1 - mousePos;

    float len2 = d.x * d.x + d.y * d.y; 
    float t = -(f.x * d.x + f.y * d.y) / len2;
    t = std::max(0.f, std::min(1.f, t));

    sf::Vector2f closest = p1 + t * d;
    sf::Vector2f diff = closest - mousePos;

    return (diff.x * diff.x + diff.y * diff.y) <= (tolerance * tolerance);
}
sf::Vector2f clampViewCenter(const sf::View& view, const sf::Vector2f& desiredCenter, float mapWidth, float mapHeight) {
    float halfW = view.getSize().x / 2.f;
    float halfH = view.getSize().y / 2.f;

    float minX = halfW;
    float maxX = mapWidth - halfW;
    float minY = halfH;
    float maxY = mapHeight - halfH;

    sf::Vector2f clamped = desiredCenter;

    if (clamped.x < minX) clamped.x = minX;
    if (clamped.x > maxX) clamped.x = maxX;
    if (clamped.y < minY) clamped.y = minY;
    if (clamped.y > maxY) clamped.y = maxY;

    return clamped;
}

Vector<Port> loadDataFromFile(Graph& g, HashMap& portMap);
void displayMap(Graph& g, const Vector<Port>& ports, const HashMap& portMap);

// --- Docking Logic ---

void addShipToQueue(Port& p, Ship s) {
    // Add ship to the correct company queue using array
    int queueIdx = p.getQueueIndex(s.companyName);
    if (queueIdx != -1) {
        p.companyQueues[queueIdx].push(s);
        cout << "Ship " << s.shipName << " added to " << s.companyName << " queue at " << p.name << endl;
    } else {
        cout << "Company " << s.companyName << " not found!" << endl;
    }
}

int calculateWaitTime(Port& p, string company) {
    int queueIdx = p.getQueueIndex(company);
    int queueSize = 0;
    if (queueIdx != -1) {
        queueSize = p.companyQueues[queueIdx].count;
    }
    // Assume each ship takes 8 hours to process
    return queueSize * 8;
}

// --- Ship Animation Struct ---
struct ShipAnimation {
    float currentX, currentY;   
    float startX, startY;         
    float endX, endY;          
    float progress;              
    float speed;                 
    sf::Color shipColor;       
    string company;                
    bool active;                    
    int currentLeg;                
    int totalLegs;               
    
    // Docking state
    bool docking;                   // Is ship docked at port
    float dockTimer;                // Time remaining at dock
    float dockDuration;            
    bool readyForNextLeg;        
    bool reachedFinalDest;     
    
    // Route info for tooltip
    string sourcePort;
    string destPort;
    string departureTime;
    string arrivalTime;
    int cost;
    int layoverMinutes;  // Layover before this leg
    int portCharge;      // Port charge if layover > 12 hours
    
    ShipAnimation() {
        currentX = currentY = 0;
        startX = startY = endX = endY = 0;
        progress = 0;
        speed = 0.4f;  
        shipColor = sf::Color::White;
        company = "";
        active = false;
        currentLeg = 0;
        totalLegs = 0;
        docking = false;
        dockTimer = 0;
        dockDuration = 1.5f;
        readyForNextLeg = false;
        reachedFinalDest = false;
        sourcePort = destPort = "";
        departureTime = arrivalTime = "";
        cost = 0;
        layoverMinutes = 0;
        portCharge = 0;
    }
    
    void start(float sx, float sy, float ex, float ey, string comp) {
        startX = sx; startY = sy;
        endX = ex; endY = ey;
        currentX = sx; currentY = sy;
        progress = 0;
        company = comp;
        active = true;
        docking = false;
        readyForNextLeg = false;
        reachedFinalDest = false;
    }
    
    void setRouteInfo(string src, string dst, string dep, string arr, int c, int layover = 0, int charge = 0) {
        sourcePort = src;
        destPort = dst;
        departureTime = dep;
        arrivalTime = arr;
        cost = c;
        layoverMinutes = layover;
        portCharge = charge;
    }
    
    void startDocking() {
        docking = true;
        dockTimer = dockDuration;
        active = false;  // Stop movement
        readyForNextLeg = false;
    }
    
    void update(float deltaTime) {
        if (docking) {
            dockTimer -= deltaTime;
            if (dockTimer <= 0) {
                docking = false;
                readyForNextLeg = true;  // Signal ready for next leg
            }
            return;
        }
        if (!active) return;
        progress += speed * deltaTime;
        if (progress >= 1.0f) {
            progress = 1.0f;
            active = false;
            // Reached destination - will dock
            currentX = endX;
            currentY = endY;
        } else {
            // Linear interpolation
            currentX = startX + (endX - startX) * progress;
            currentY = startY + (endY - startY) * progress;
        }
    }
};
// --- Company Color Mapping ---
sf::Color getCompanyColor(string company) {
    if (company == "MaerskLine") return sf::Color(0, 102, 204);      // Blue
    if (company == "HapagLloyd") return sf::Color(255, 102, 0);      // Orange
    if (company == "CMA_CGM") return sf::Color(0, 153, 153);         // Teal
    if (company == "COSCO") return sf::Color(204, 0, 0);             // Red
    if (company == "Evergreen") return sf::Color(0, 153, 0);         // Green
    if (company == "MSC") return sf::Color(255, 204, 0);             // Yellow
    if (company == "ONE") return sf::Color(255, 0, 102);             // Pink
    if (company == "YangMing") return sf::Color(153, 51, 255);       // Purple
    if (company == "ZIM") return sf::Color(0, 204, 255);             // Cyan
    if (company == "PIL") return sf::Color(102, 51, 0);              // Brown
    return sf::Color(150, 150, 150);                                  // Default gray
}

// --- Draw Dashed Line (for layover visualization) ---
void drawDashedLine(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to, sf::Color color, float dashLength = 10.f, float gapLength = 5.f) {
    sf::Vector2f dir = to - from;
    float length = sqrt(dir.x * dir.x + dir.y * dir.y);
    if (length == 0) return;
    dir /= length;
    
    float drawn = 0.f;
    bool drawing = true;
    
    while (drawn < length) {
        float segLen = drawing ? dashLength : gapLength;
        if (drawn + segLen > length) segLen = length - drawn;
        
        if (drawing) {
            sf::Vector2f start = from + dir * drawn;
            sf::Vector2f end = from + dir * (drawn + segLen);
            sf::Vertex line[] = {
                sf::Vertex(start, color),
                sf::Vertex(end, color)
            };
            window.draw(line, 2, sf::Lines);
        }
        drawn += segLen;
        drawing = !drawing;
    }
}

// --- Draw Dashed Circle (for queue visualization at ports) ---
void drawDashedCircle(sf::RenderWindow& window, sf::Vector2f center, float radius, sf::Color color, int segments = 24) {
    float angleStep = 2.f * 3.14159265f / segments;
    for (int i = 0; i < segments; i += 2) {
        float angle1 = i * angleStep;
        float angle2 = (i + 1) * angleStep;
        sf::Vector2f p1(center.x + radius * cos(angle1), center.y + radius * sin(angle1));
        sf::Vector2f p2(center.x + radius * cos(angle2), center.y + radius * sin(angle2));
        sf::Vertex line[] = {
            sf::Vertex(p1, color),
            sf::Vertex(p2, color)
        };
        window.draw(line, 2, sf::Lines);
    }
}

// --- Draw Multi-leg Route Panel ---
void drawMultiLegPanel(sf::RenderWindow& window, sf::Font& font, RouteLeg* head,float panelX, float panelY, float panelWidth, float panelHeight) {
    // Panel background
    sf::RectangleShape panel(sf::Vector2f(panelWidth, panelHeight));
    panel.setFillColor(sf::Color(15, 15, 25, 230));
    panel.setOutlineColor(sf::Color(255, 215, 0));
    panel.setOutlineThickness(2.f);
    panel.setPosition(panelX, panelY);
    window.draw(panel);
    
    // Title
    sf::Text title("Multi-Leg Journey", font, 18);
    title.setFillColor(sf::Color(255, 215, 0));
    title.setStyle(sf::Text::Bold);
    title.setPosition(panelX + 10, panelY + 10);
    window.draw(title);
    
    if (head == nullptr) {
        sf::Text noRoute("No route selected", font, 14);
        noRoute.setFillColor(sf::Color(150, 150, 150));
        noRoute.setPosition(panelX + 10, panelY + 50);
        window.draw(noRoute);
        return;
    }
    
    // Draw each leg as a box with arrow
    float legY = panelY + 45;
    float legHeight = 55.f;
    float legWidth = panelWidth - 20;
    int legNum = 1;
    RouteLeg* temp = head;
    
    while (temp != nullptr && legY + legHeight < panelY + panelHeight - 10) {
        // Leg box
        sf::RectangleShape legBox(sf::Vector2f(legWidth, legHeight - 5));
        legBox.setFillColor(sf::Color(35, 35, 50));
        legBox.setOutlineColor(getCompanyColor(temp->company));
        legBox.setOutlineThickness(1.f);
        legBox.setPosition(panelX + 10, legY);
        window.draw(legBox);
        
        // Leg number
        sf::Text legLabel("Leg " + to_string(legNum), font, 10);
        legLabel.setFillColor(sf::Color(255, 215, 0));
        legLabel.setPosition(panelX + 15, legY + 3);
        window.draw(legLabel);
        
        // Route info
        sf::Text routeText(temp->sourcePort + " -> " + temp->destPort, font, 12);
        routeText.setFillColor(sf::Color::White);
        routeText.setPosition(panelX + 15, legY + 18);
        window.draw(routeText);
        
        // Time info
        sf::Text timeText(temp->departureTime + " - " + temp->arrivalTime, font, 10);
        timeText.setFillColor(sf::Color(180, 180, 180));
        timeText.setPosition(panelX + 15, legY + 35);
        window.draw(timeText);
        
        // Company badge
        sf::Text compText(temp->company, font, 9);
        compText.setFillColor(getCompanyColor(temp->company));
        compText.setPosition(panelX + legWidth - 60, legY + 5);
        window.draw(compText);
        
        // Arrow to next leg
        if (temp->next != nullptr) {
            float arrowX = panelX + panelWidth / 2;
            float arrowY = legY + legHeight - 2;
            sf::ConvexShape arrow;
            arrow.setPointCount(3);
            arrow.setPoint(0, sf::Vector2f(arrowX - 8, arrowY));
            arrow.setPoint(1, sf::Vector2f(arrowX + 8, arrowY));
            arrow.setPoint(2, sf::Vector2f(arrowX, arrowY + 10));
            arrow.setFillColor(sf::Color(255, 215, 0));
            window.draw(arrow);
        }
        
        legY += legHeight + 8;
        legNum++;
        temp = temp->next;
    }
}

// --- Draw Legend Panel ---
void drawLegendPanel(sf::RenderWindow& window, sf::Font& font, float x, float y) {
    float boxWidth = 150.f;
    float boxHeight = 180.f;
    
    sf::RectangleShape bg(sf::Vector2f(boxWidth, boxHeight));
    bg.setFillColor(sf::Color(20, 20, 30, 220));
    bg.setOutlineColor(sf::Color(100, 100, 100));
    bg.setOutlineThickness(1.f);
    bg.setPosition(x, y);
    window.draw(bg);
    
    sf::Text title("Companies", font, 12);
    title.setFillColor(sf::Color(255, 215, 0));
    title.setPosition(x + 10, y + 5);
    window.draw(title);
    
    Vector<string> companies;
    companies.push_back("MaerskLine");
    companies.push_back("HapagLloyd");
    companies.push_back("CMA_CGM");
    companies.push_back("COSCO");
    companies.push_back("Evergreen");
    companies.push_back("MSC");
    companies.push_back("ZIM");
    
    float itemY = y + 25;
    for (int i = 0; i < companies.size(); i++) {
        sf::RectangleShape colorBox(sf::Vector2f(12, 12));
        colorBox.setFillColor(getCompanyColor(companies[i]));
        colorBox.setPosition(x + 10, itemY);
        window.draw(colorBox);
        
        sf::Text label(companies[i], font, 10);
        label.setFillColor(sf::Color::White);
        label.setPosition(x + 28, itemY - 2);
        window.draw(label);
        
        itemY += 20;
    }
}

// --- Draw Company Filter Menu ---
struct FilterState {
    string selectedCompany;
    string avoidPort;
    int maxCost;
    bool filterActive;
    bool showLegend;
    bool showMultiLeg;
    bool showQueueInfo;
    
    FilterState() {
        selectedCompany = "";
        avoidPort = "";
        maxCost = -1;
        filterActive = false;
        showLegend = false;
        showMultiLeg = false;
        showQueueInfo = false;
    }
};

// --- Draw Queue Info at Port ---
void drawPortQueueInfo(sf::RenderWindow& window, sf::Font& font, const Port& port, sf::Vector2f pos) {
    // Count total ships in all queues using array
    int totalQueue = 0;
    for (int i = 0; i < 5; i++) {
        totalQueue += port.companyQueues[i].count;
    }
    
    if (totalQueue == 0) return;
    
    // Draw dashed circle around port
    drawDashedCircle(window, sf::Vector2f(port.x, port.y + 60.f), 20.f, sf::Color(255, 165, 0));
    
    // Queue count badge
    sf::CircleShape badge(10.f);
    badge.setFillColor(sf::Color(255, 100, 100));
    badge.setPosition(port.x + 8, port.y + 45);
    window.draw(badge);
    
    sf::Text countText(to_string(totalQueue), font, 10);
    countText.setFillColor(sf::Color::White);
    countText.setPosition(port.x + 12, port.y + 47);
    window.draw(countText);
}

// --- Draw Boat Icon ---
void drawBoat(sf::RenderWindow& window, float x, float y, float angle, sf::Color color, float size = 10.f) {
    // Boat shape: hull (bottom) + cabin (top)
    sf::ConvexShape hull;
    hull.setPointCount(6);
    
    // Create boat shape relative to angle
    float cos_a = cos(angle);
    float sin_a = sin(angle);
    
    // Hull points (boat shaped)
    float hullLength = size * 1.2f;
    float hullWidth = size * 0.6f;
    
    // Front point (bow)
    hull.setPoint(0, sf::Vector2f(x + hullLength * cos_a, y + hullLength * sin_a));
    // Front right
    hull.setPoint(1, sf::Vector2f(x + (hullLength * 0.3f) * cos_a - hullWidth * sin_a, 
                                   y + (hullLength * 0.3f) * sin_a + hullWidth * cos_a));
    // Back right
    hull.setPoint(2, sf::Vector2f(x - (hullLength * 0.6f) * cos_a - hullWidth * sin_a, 
                                   y - (hullLength * 0.6f) * sin_a + hullWidth * cos_a));
    // Back (stern)
    hull.setPoint(3, sf::Vector2f(x - (hullLength * 0.7f) * cos_a, y - (hullLength * 0.7f) * sin_a));
    // Back left
    hull.setPoint(4, sf::Vector2f(x - (hullLength * 0.6f) * cos_a + hullWidth * sin_a, 
                                   y - (hullLength * 0.6f) * sin_a - hullWidth * cos_a));
    // Front left
    hull.setPoint(5, sf::Vector2f(x + (hullLength * 0.3f) * cos_a + hullWidth * sin_a, 
                                   y + (hullLength * 0.3f) * sin_a - hullWidth * cos_a));
    
    hull.setFillColor(color);
    hull.setOutlineColor(sf::Color::White);
    hull.setOutlineThickness(1.f);
    window.draw(hull);
    
    // Small cabin rectangle
    sf::RectangleShape cabin(sf::Vector2f(size * 0.4f, size * 0.3f));
    cabin.setOrigin(size * 0.2f, size * 0.15f);
    cabin.setPosition(x - (hullLength * 0.1f) * cos_a, y - (hullLength * 0.1f) * sin_a);
    cabin.setRotation(angle * 180.f / 3.14159265f);
    cabin.setFillColor(sf::Color(255, 255, 255, 200));
    window.draw(cabin);
}

// --- Draw Animated Ship with Docking ---
void drawAnimatedShip(sf::RenderWindow& window, const ShipAnimation& anim, sf::Color color) {
    if (!anim.active && !anim.docking) return;
    
    // Calculate direction angle
    float dx = anim.endX - anim.startX;
    float dy = anim.endY - anim.startY;
    float angle = atan2(dy, dx);
    
    // Draw the boat
    drawBoat(window, anim.currentX, anim.currentY, angle, color, 10.f);
}

// --- Draw Docking Info Tooltip ---
void drawDockingTooltip(sf::RenderWindow& window, sf::Font& font, const ShipAnimation& anim) {
    if (!anim.docking) return;
    
    bool hasPenalty = (anim.portCharge > 0);
    float boxWidth = 200.f;
    float boxHeight = hasPenalty ? 100.f : 80.f;
    float x = anim.currentX + 15;
    float y = anim.currentY - 40;
    
    // Shadow
    sf::RectangleShape shadow(sf::Vector2f(boxWidth, boxHeight));
    shadow.setFillColor(sf::Color(0, 0, 0, 120));
    shadow.setPosition(x + 3, y + 3);
    window.draw(shadow);
    
    // Box - red border if penalty
    sf::RectangleShape box(sf::Vector2f(boxWidth, boxHeight));
    box.setFillColor(sf::Color(20, 20, 35, 240));
    box.setOutlineColor(hasPenalty ? sf::Color(255, 80, 80) : anim.shipColor);
    box.setOutlineThickness(2.f);
    box.setPosition(x, y);
    window.draw(box);
    
    // Port name
    sf::Text portText("Docked at: " + anim.destPort, font, 11);
    portText.setFillColor(sf::Color(255, 215, 0));
    portText.setPosition(x + 8, y + 5);
    window.draw(portText);
    
    // Route info
    stringstream ss;
    ss << anim.departureTime << " -> " << anim.arrivalTime << "\n";
    ss << "Fuel: $" << anim.cost;
    sf::Text infoText(ss.str(), font, 10);
    infoText.setFillColor(sf::Color::White);
    infoText.setPosition(x + 8, y + 22);
    window.draw(infoText);
    
    // Penalty info if layover > 12 hours
    if (hasPenalty) {
        int hrs = anim.layoverMinutes / 60;
        int mins = anim.layoverMinutes % 60;
        stringstream penaltySS;
        penaltySS << "Layover: " << hrs << "h " << mins << "m | Charge: $" << anim.portCharge;
        sf::Text penaltyText(penaltySS.str(), font, 10);
        penaltyText.setFillColor(sf::Color(255, 100, 100));
        penaltyText.setPosition(x + 8, y + 55);
        window.draw(penaltyText);
    }
    
    // Company
    sf::Text compText(anim.company, font, 9);
    compText.setFillColor(anim.shipColor);
    compText.setPosition(x + 8, y + boxHeight - 18);
    window.draw(compText);
}

// --- Draw Horizontal Multi-leg Panel (Bottom of Screen) ---
void drawHorizontalMultiLegPanel(sf::RenderWindow& window, sf::Font& font, RouteLeg* head,float panelY, float panelWidth, float panelHeight) {
    if (head == nullptr) return;
    
    // Panel background
    sf::RectangleShape panel(sf::Vector2f(panelWidth, panelHeight));
    panel.setFillColor(sf::Color(15, 15, 25, 230));
    panel.setOutlineColor(sf::Color(255, 215, 0));
    panel.setOutlineThickness(2.f);
    panel.setPosition(0, panelY);
    window.draw(panel);
    
    // Count legs for spacing
    int legCount = 0;
    RouteLeg* temp = head;
    while (temp != nullptr) {
        legCount++;
        temp = temp->next;
    }
    
    // Calculate spacing
    float boxWidth = 80.f;
    float arrowWidth = 30.f;
    float totalWidth = legCount * boxWidth + (legCount) * arrowWidth;
    float startX = (panelWidth - totalWidth) / 2.f;
    if (startX < 10) startX = 10;
    
    float currentX = startX;
    float boxY = panelY + 15;
    float boxHeight = panelHeight - 30;
    
    temp = head;
    bool first = true;
    while (temp != nullptr) {
        // Draw port box
        sf::RectangleShape portBox(sf::Vector2f(boxWidth, boxHeight));
        portBox.setFillColor(sf::Color(35, 35, 55));
        portBox.setOutlineColor(getCompanyColor(temp->company));
        portBox.setOutlineThickness(2.f);
        portBox.setPosition(currentX, boxY);
        window.draw(portBox);
        
        // Port name (source for first, dest for all)
        string portName = first ? temp->sourcePort : temp->destPort;
        sf::Text portText(portName, font, 10);
        portText.setFillColor(sf::Color::White);
        // Center text
        float textWidth = portText.getLocalBounds().width;
        portText.setPosition(currentX + (boxWidth - textWidth) / 2.f, boxY + boxHeight / 2.f - 6);
        window.draw(portText);
        
        currentX += boxWidth;
        
        // Draw arrow to next
        if (temp->next != nullptr || !first) {
            // Arrow line
            sf::Vertex line[] = {
                sf::Vertex(sf::Vector2f(currentX, boxY + boxHeight / 2.f), sf::Color(255, 215, 0)),
                sf::Vertex(sf::Vector2f(currentX + arrowWidth - 5, boxY + boxHeight / 2.f), sf::Color(255, 215, 0))
            };
            window.draw(line, 2, sf::Lines);
            
            // Arrow head
            sf::ConvexShape arrow;
            arrow.setPointCount(3);
            float arrowX = currentX + arrowWidth;
            float arrowY = boxY + boxHeight / 2.f;
            arrow.setPoint(0, sf::Vector2f(arrowX, arrowY));
            arrow.setPoint(1, sf::Vector2f(arrowX - 8, arrowY - 5));
            arrow.setPoint(2, sf::Vector2f(arrowX - 8, arrowY + 5));
            arrow.setFillColor(sf::Color(255, 215, 0));
            window.draw(arrow);
            
            currentX += arrowWidth;
        }
        
        // For dest box on last leg
        if (temp->next == nullptr && temp != head) {
            // Draw final destination
            sf::RectangleShape destBox(sf::Vector2f(boxWidth, boxHeight));
            destBox.setFillColor(sf::Color(0, 80, 0));  // Green for destination
            destBox.setOutlineColor(sf::Color(0, 255, 0));
            destBox.setOutlineThickness(2.f);
            destBox.setPosition(currentX, boxY);
            window.draw(destBox);
            
            sf::Text destText(temp->destPort, font, 10);
            destText.setFillColor(sf::Color::White);
            float tw = destText.getLocalBounds().width;
            destText.setPosition(currentX + (boxWidth - tw) / 2.f, boxY + boxHeight / 2.f - 6);
            window.draw(destText);
        }
        
        first = false;
        temp = temp->next;
    }
}

