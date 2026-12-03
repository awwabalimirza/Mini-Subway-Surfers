#pragma once
#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include <sstream>
#include <cmath>
#include <cstdlib>
#include <ctime>

#include "LinearDS.h"
#include "TreesDS.h"
#include "GraphHeapHashDS.h"

struct PlayerProfile {
    std::string username;
    int bankCoins;
    int bestScore;
    int totalRuns;
};

enum GameState {
    STATE_LOGIN = 0,
    STATE_PLAYING = 1,
    STATE_CRASH_PROMPT = 2,
    STATE_GAMEOVER = 3
};

enum RightTab {
    TAB_METRO = 0,
    TAB_SHOP = 1,
    TAB_HISTORY = 2,
    TAB_MONITOR = 3
};

class SubwayGame {
private:
    static const int WIN_W = 1180;
    static const int WIN_H = 720;
    static const int TRACK_W = 600;

    sf::RenderWindow window;
    sf::Font font;

    // --- All 10 Mandatory Custom Data Structures ---
    TrackGrid trackGrid;                   // 1. Array (12x3 grid + 3 buff slots)
    EntityList activeEntities;             // 2. Linked List (scrolling track objects)
    StateStack rewindStack;                // 3. Stack (LIFO Time-Rewind snapshots)
    SimpleQueue<WavePattern> waveQueue;    // 4. Queue (FIFO validated wave spawner)
    DirectorBinaryTree directorTree;       // 5. Binary Tree (Non-BST decision director)
    ShopBST shopBst;                       // 6. BST (Alphabetical gear catalog)
    RunAVLTree runHistory;                 // 7. AVL Tree (Sequential RunID ledger)
    MaxHeap leaderboard;                   // 8. Heap (Max-Heap Top-K; Min-Heap in Graph)
    MetroGraph metro;                      // 9. Graph (Subway map + Dijkstra & BFS)
    HashTable<PlayerProfile> profiles;     // 10. Hashing (Username -> Profile)

    // --- Game & UI State ---
    GameState state;
    RightTab activeTab;

    std::string currentUser;
    std::string loginInput;
    std::string loginError;
    bool typingLogin;

    int playerLane;
    float playerX;
    float playerY;
    float jumpTimer;
    float invulnTimer;
    float speed;
    float distance;
    float trackScroll;
    int score;
    int runCoins;
    int rewindCharges;
    bool hasSneakers;

    int nextEntityId;
    int nextRunId;
    float spawnTimer;
    float snapshotTimer;
    float stationProgress;

    // Graph / Route Tracking
    int currentStation;
    int targetStation;
    int inspectorStation;
    int activeRoute[MetroGraph::MAX_STATIONS];
    int activeRouteLen;
    int activeRouteCost;
    int routeStepIdx;
    int inspectorHops;

    // Status messages for demo visibility
    std::string lastDirectorTrace;
    std::string statusBanner;
    float bannerTimer;
    bool rangeFilterLast5;

    float laneCenterX(int lane) const {
        return 150.0f + lane * 150.0f;
    }

    void showBanner(const std::string& msg) {
        statusBanner = msg;
        bannerTimer = 3.5f;
    }

    std::string trimName(const std::string& s) const {
        size_t start = 0;
        while (start < s.size() && s[start] == ' ') start++;
        size_t end = s.size();
        while (end > start && s[end - 1] == ' ') end--;
        return s.substr(start, end - start);
    }

    void drawText(const std::string& str, float x, float y, unsigned int size,
                  sf::Color color = sf::Color::White) {
        sf::Text txt(font, str, size);
        txt.setPosition({x, y});
        txt.setFillColor(color);
        window.draw(txt);
    }

    void drawRect(float x, float y, float w, float h, sf::Color fill,
                  sf::Color outline = sf::Color::Transparent, float outThick = 0.0f) {
        sf::RectangleShape r({w, h});
        r.setPosition({x, y});
        r.setFillColor(fill);
        if (outThick > 0.0f) {
            r.setOutlineColor(outline);
            r.setOutlineThickness(outThick);
        }
        window.draw(r);
    }

    void initFont() {
        if (font.openFromFile("C:/Windows/Fonts/consola.ttf")) return;
        if (font.openFromFile("C:/Windows/Fonts/arial.ttf")) return;
        (void)font.openFromFile("C:/Windows/Fonts/segoeui.ttf");
    }

    void initWorldData() {
        // 1. Build Subway Graph (8 stations with 2D coordinates inside right panel)
        metro.addStation("Central",  70.f,  155.f);
        metro.addStation("BlueArea", 190.f, 95.f);
        metro.addStation("ZeroPt",   195.f, 225.f);
        metro.addStation("Saddar",   325.f, 80.f);
        metro.addStation("Faizabad", 320.f, 175.f);
        metro.addStation("G9Hub",    315.f, 275.f);
        metro.addStation("Depot",    450.f, 125.f);
        metro.addStation("Vault",    460.f, 235.f);

        metro.addRail("Central",  "BlueArea", 2);
        metro.addRail("Central",  "ZeroPt",   4);
        metro.addRail("BlueArea", "Saddar",   5);
        metro.addRail("BlueArea", "Faizabad", 3);
        metro.addRail("ZeroPt",   "Faizabad", 2);
        metro.addRail("ZeroPt",   "G9Hub",    3);
        metro.addRail("Saddar",   "Depot",    2);
        metro.addRail("Faizabad", "Depot",    4);
        metro.addRail("Faizabad", "Vault",    6);
        metro.addRail("G9Hub",    "Vault",    3);
        metro.addRail("Depot",    "Vault",    2);

        // 2. Populate Shop BST in balanced order
        shopBst.insert({"Magnet",     "Pulls coins (mid-list del)", 15, 0});
        shopBst.insert({"Hoverboard", "Absorbs 1 train crash",      20, 0});
        shopBst.insert({"Sneakers",   "Longer jump over barriers",  25, 0});
        shopBst.insert({"Jetpack",    "Fly safely + auto-route",    30, 0});
        shopBst.insert({"Rewind",     "+1 Stack Time-Rewind charge",15, 1});
        shopBst.insert({"Turbo",      "+100 bonus score boost",     10, 0});

        // 3. Start with clean profiles, leaderboard, and run ledger (no dummy data)
        currentUser = "";
        loginInput = "";
        loginError = "";
        typingLogin = true;
        nextRunId = 1;

        currentStation = metro.lookupStationId("Central");
        targetStation  = metro.lookupStationId("Vault");
        inspectorStation = metro.lookupStationId("Saddar");
        recomputeMetroPaths();
    }

    void recomputeMetroPaths() {
        metro.dijkstra(currentStation, targetStation, activeRoute, activeRouteLen, activeRouteCost);
        routeStepIdx = 0;
        inspectorHops = metro.bfsHops(inspectorStation, currentStation);
    }

    void refillWaveQueue() {
        while (waveQueue.size() < 3) {
            WavePattern w = directorTree.decideNextWave(
                speed,
                rewindCharges,
                trackGrid.isBuffActive(BUFF_HOVERBOARD),
                trackGrid.isBuffActive(BUFF_MAGNET),
                runCoins,
                std::rand(),
                lastDirectorTrace
            );
            waveQueue.enqueue(w);
        }
    }

    void startNewRun() {
        if (currentUser.empty()) {
            state = STATE_LOGIN;
            typingLogin = true;
            loginError = "Please enter your name first!";
            return;
        }

        activeEntities.clear();
        rewindStack.clear();
        waveQueue.clear();
        trackGrid.clearGrid();
        trackGrid.clearBuffs();

        playerLane = 1;
        playerX = laneCenterX(1);
        playerY = 560.0f;
        jumpTimer = 0.0f;
        invulnTimer = 0.0f;
        speed = 290.0f;
        distance = 0.0f;
        trackScroll = 0.0f;
        score = 0;
        runCoins = 0;
        spawnTimer = 0.8f;
        snapshotTimer = 0.0f;
        stationProgress = 0.0f;

        ShopItem* rew = shopBst.search("Rewind");
        rewindCharges = (rew && rew->owned > 0) ? rew->owned : 1;
        ShopItem* snk = shopBst.search("Sneakers");
        hasSneakers = (snk && snk->owned > 0);

        currentStation = metro.lookupStationId("Central");
        inspectorStation = metro.lookupStationId("Saddar");
        if (targetStation == currentStation) targetStation = metro.lookupStationId("Vault");
        recomputeMetroPaths();

        refillWaveQueue();
        pushSnapshot();

        state = STATE_PLAYING;
        typingLogin = false;
    }

    void submitLoginAndStart() {
        std::string clean = trimName(loginInput);
        if (clean.empty()) {
            loginError = "Name cannot be empty! Type your name to start.";
            return;
        }
        loginError = "";
        loginInput = clean;
        switchOrCreateUser(clean);
        startNewRun();
    }

    void pushSnapshot() {
        rewindStack.push({playerLane, score, runCoins, distance, speed, currentStation});
    }

    bool triggerStackRewind() {
        if (rewindCharges <= 0 || rewindStack.isEmpty()) {
            showBanner("No Rewind charges or stack empty!");
            return false;
        }
        PlayerSnapshot snap;
        int pops = 0;
        while (pops < 3 && rewindStack.pop(snap)) pops++;

        playerLane = snap.lane;
        playerX = laneCenterX(playerLane);
        score = snap.score;
        runCoins = snap.coins;
        distance = snap.distance;
        speed = snap.speed;
        currentStation = snap.currentStation;
        rewindCharges--;
        invulnTimer = 1.6f;
        jumpTimer = 0.0f;

        // Clear immediate hazards in danger zone via Linked List mid-list deletion
        EntityNode* prev = nullptr;
        EntityNode* curr = activeEntities.getHead();
        while (curr) {
            bool danger = (curr->data.type == ENT_TRAIN || curr->data.type == ENT_BARRIER)
                          && curr->data.y > 260.0f;
            if (danger) {
                EntityNode* toDel = curr;
                curr = curr->next;
                activeEntities.removeNode(prev, toDel);
            } else {
                prev = curr;
                curr = curr->next;
            }
        }

        recomputeMetroPaths();
        state = STATE_PLAYING;
        showBanner("STACK REWIND! Popped " + std::to_string(pops) + " states.");
        return true;
    }

    void finishRun() {
        state = STATE_GAMEOVER;
        std::string stName = metro.getStation(currentStation).name;

        // 1. Insert sequential RunID into AVL Tree
        RunRecord rec = {nextRunId, currentUser, score, runCoins, stName};
        runHistory.insert(rec);

        // 2. Push into Max-Heap Leaderboard
        leaderboard.push({score, nextRunId, currentUser});
        nextRunId++;

        // 3. Update Player Profile in Hash Table
        PlayerProfile* prof = profiles.find(currentUser);
        if (prof) {
            prof->bankCoins += runCoins;
            prof->totalRuns++;
            if (score > prof->bestScore) prof->bestScore = score;
        }

        activeTab = TAB_HISTORY;
        showBanner("Logged Run #" + std::to_string(rec.runId) + " to AVL Tree & Max-Heap!");
    }

    void switchOrCreateUser(const std::string& rawName) {
        std::string clean = trimName(rawName);
        if (clean.empty()) return;
        PlayerProfile* existing = profiles.find(clean);
        if (existing) {
            currentUser = clean;
            showBanner("Hash Hit! Welcome back, " + clean + "!");
        } else {
            profiles.insert(clean, {clean, 40, 0, 0});
            currentUser = clean;
            showBanner("Hash Insert! Created new profile: " + clean + " (+40c)");
        }
    }

    void buyShopItem(const std::string& itemName) {
        if (currentUser.empty()) {
            showBanner("Enter your player name first to use the Shop!");
            return;
        }
        ShopItem* item = shopBst.search(itemName);         // Genuine BST search
        PlayerProfile* prof = profiles.find(currentUser);  // Genuine Hash lookup
        if (!item || !prof) return;

        int available = prof->bankCoins + ((state == STATE_PLAYING) ? runCoins : 0);
        if (available < item->cost) {
            showBanner("Need " + std::to_string(item->cost) + " coins for " + item->name);
            return;
        }

        if (prof->bankCoins >= item->cost) {
            prof->bankCoins -= item->cost;
        } else {
            int rem = item->cost - prof->bankCoins;
            prof->bankCoins = 0;
            runCoins -= rem;
        }

        item->owned++;
        if (item->name == "Magnet") trackGrid.activateBuff(BUFF_MAGNET, 10.0f);
        else if (item->name == "Hoverboard") trackGrid.activateBuff(BUFF_HOVERBOARD, 14.0f);
        else if (item->name == "Jetpack") trackGrid.activateBuff(BUFF_JETPACK, 7.0f);
        else if (item->name == "Rewind") rewindCharges++;
        else if (item->name == "Sneakers") hasSneakers = true;
        else if (item->name == "Turbo") score += 100;

        showBanner("BST Search -> Bought " + item->name + "!");
    }

    void spawnNextWave() {
        refillWaveQueue();
        WavePattern w;
        if (!waveQueue.dequeue(w)) return;

        for (int lane = 0; lane < 3; ++lane) {
            if (w.lanes[lane] == 0) continue;
            EntityType t = static_cast<EntityType>(w.lanes[lane]);
            float h = (t == ENT_TRAIN) ? 130.0f : (t == ENT_BARRIER ? 28.0f : 30.0f);
            activeEntities.pushFront({nextEntityId++, t, lane, -h - 10.0f, h});

            if (t == ENT_COIN) {
                activeEntities.pushFront({nextEntityId++, ENT_COIN, lane, -95.0f, 30.0f});
                activeEntities.pushFront({nextEntityId++, ENT_COIN, lane, -155.0f, 30.0f});
            }
        }
    }

    void updateGameplay(float dt) {
        if (bannerTimer > 0.0f) bannerTimer -= dt;
        if (state != STATE_PLAYING) return;

        float targetX = laneCenterX(playerLane);
        playerX += (targetX - playerX) * (dt * 14.0f < 1.0f ? dt * 14.0f : 1.0f);

        if (jumpTimer > 0.0f) jumpTimer -= dt;
        if (invulnTimer > 0.0f) invulnTimer -= dt;
        trackGrid.updateBuffs(dt);

        float curSpeed = trackGrid.isBuffActive(BUFF_JETPACK) ? speed * 1.45f : speed;
        speed += dt * 7.5f;
        if (speed > 560.0f) speed = 560.0f;

        distance += curSpeed * dt * 0.1f;
        score += static_cast<int>(curSpeed * dt * 0.08f);
        trackScroll = std::fmod(trackScroll + curSpeed * dt, 60.0f);

        // Advance along Dijkstra's Subway Route every ~130m
        stationProgress += curSpeed * dt * 0.1f;
        if (stationProgress >= 130.0f) {
            stationProgress = 0.0f;
            if (routeStepIdx + 1 < activeRouteLen) {
                routeStepIdx++;
                currentStation = activeRoute[routeStepIdx];
                inspectorHops = metro.bfsHops(inspectorStation, currentStation);

                if (currentStation == targetStation) {
                    score += 200;
                    runCoins += 15;
                    showBanner("REACHED " + metro.getStation(targetStation).name + "! +200 Score, +15 Coins!");
                    targetStation = (targetStation == metro.lookupStationId("Vault"))
                                        ? metro.lookupStationId("Central")
                                        : metro.lookupStationId("Vault");
                    recomputeMetroPaths();
                } else {
                    showBanner("Arrived at " + metro.getStation(currentStation).name +
                               " (Inspector " + std::to_string(inspectorHops) + " hops away)");
                }
            }
        }

        // Push Stack Snapshot every 0.45s
        snapshotTimer += dt;
        if (snapshotTimer >= 0.45f) {
            snapshotTimer = 0.0f;
            pushSnapshot();
        }

        // Spawn next wave from FIFO Queue
        spawnTimer -= dt;
        if (spawnTimer <= 0.0f) {
            spawnNextWave();
            spawnTimer = 1.05f - (speed - 290.0f) * 0.0012f;
            if (spawnTimer < 0.52f) spawnTimer = 0.52f;
        }

        // Update Linked List entities, rebuild 12x3 Array Grid, check collisions
        trackGrid.clearGrid();
        bool magnetOn = trackGrid.isBuffActive(BUFF_MAGNET);
        bool jetpackOn = trackGrid.isBuffActive(BUFF_JETPACK);
        bool crashed = false;

        EntityNode* prev = nullptr;
        EntityNode* curr = activeEntities.getHead();

        while (curr) {
            curr->data.y += curSpeed * dt;
            float ey = curr->data.y;
            float eh = curr->data.height;
            int elane = curr->data.lane;
            EntityType etype = curr->data.type;

            if (ey > WIN_H + 60.0f) {
                EntityNode* toDel = curr;
                curr = curr->next;
                activeEntities.removeNode(prev, toDel);
                continue;
            }

            if (magnetOn && etype == ENT_COIN && ey > playerY - 170.0f && ey < playerY + 70.0f) {
                runCoins++;
                score += 10;
                EntityNode* toDel = curr;
                curr = curr->next;
                activeEntities.removeNode(prev, toDel);
                continue;
            }

            int row = static_cast<int>((ey - 60.0f) / 50.0f);
            if (row >= 0 && row < TrackGrid::ROWS) {
                trackGrid.setCell(row, elane, static_cast<int>(etype));
            }

            bool yOverlap = (ey + eh > playerY - 22.0f) && (ey < playerY + 24.0f);
            if (elane == playerLane && yOverlap) {
                if (etype == ENT_COIN) {
                    runCoins++;
                    score += 10;
                    EntityNode* toDel = curr;
                    curr = curr->next;
                    activeEntities.removeNode(prev, toDel);
                    continue;
                } else if (etype == ENT_MAGNET) {
                    trackGrid.activateBuff(BUFF_MAGNET, 8.0f);
                    showBanner("Magnet Active! Deleting coins mid-list.");
                    EntityNode* toDel = curr;
                    curr = curr->next;
                    activeEntities.removeNode(prev, toDel);
                    continue;
                } else if (etype == ENT_HOVERBOARD) {
                    trackGrid.activateBuff(BUFF_HOVERBOARD, 12.0f);
                    showBanner("Hoverboard Active! Absorbs next crash.");
                    EntityNode* toDel = curr;
                    curr = curr->next;
                    activeEntities.removeNode(prev, toDel);
                    continue;
                } else if (etype == ENT_REWIND) {
                    rewindCharges++;
                    showBanner("+1 Stack Time-Rewind Charge!");
                    EntityNode* toDel = curr;
                    curr = curr->next;
                    activeEntities.removeNode(prev, toDel);
                    continue;
                } else if (etype == ENT_JETPACK) {
                    trackGrid.activateBuff(BUFF_JETPACK, 6.0f);
                    recomputeMetroPaths();
                    showBanner("Jetpack Boost! Dijkstra safest route locked.");
                    EntityNode* toDel = curr;
                    curr = curr->next;
                    activeEntities.removeNode(prev, toDel);
                    continue;
                } else if (etype == ENT_TRAIN || etype == ENT_BARRIER) {
                    bool jumpedBarrier = (etype == ENT_BARRIER && jumpTimer > 0.0f);
                    if (!jetpackOn && !jumpedBarrier && invulnTimer <= 0.0f) {
                        if (trackGrid.isBuffActive(BUFF_HOVERBOARD)) {
                            trackGrid.clearBuff(BUFF_HOVERBOARD);
                            invulnTimer = 1.2f;
                            showBanner("Hoverboard smashed obstacle! (Linked List delete)");
                            EntityNode* toDel = curr;
                            curr = curr->next;
                            activeEntities.removeNode(prev, toDel);
                            continue;
                        } else {
                            crashed = true;
                        }
                    }
                }
            }

            prev = curr;
            curr = curr->next;
        }

        if (crashed) {
            if (rewindCharges > 0 && !rewindStack.isEmpty()) {
                state = STATE_CRASH_PROMPT;
                showBanner("CRASHED! Press R to Time-Rewind (Stack) or ENTER to end run.");
            } else {
                finishRun();
            }
        }
    }

    void handleMouseClick(float mx, float my) {
        // Start Run button on the Login screen
        if (state == STATE_LOGIN) {
            if (mx >= 185.f && mx <= 415.f && my >= 368.f && my <= 412.f) {
                submitLoginAndStart();
                return;
            }
            if (mx >= 110.f && mx <= 490.f && my >= 292.f && my <= 336.f) {
                typingLogin = true;
                return;
            }
        }

        // Right Panel Tab Buttons (y: 62..96)
        if (mx >= TRACK_W + 15.f && my >= 62.f && my <= 96.f) {
            float rx = mx - (TRACK_W + 15.f);
            int idx = static_cast<int>(rx / 138.f);
            if (idx >= 0 && idx < 4) activeTab = static_cast<RightTab>(idx);
            return;
        }

        // Top-right Login box click (for switching user mid-session)
        if (mx >= TRACK_W + 15.f && mx <= TRACK_W + 310.f && my >= 12.f && my <= 48.f) {
            typingLogin = true;
            return;
        } else if (state != STATE_LOGIN) {
            if (typingLogin && !trimName(loginInput).empty()) switchOrCreateUser(loginInput);
            typingLogin = false;
        }

        // Tab-specific clicks
        if (activeTab == TAB_METRO) {
            float ox = TRACK_W + 20.f;
            float oy = 115.f;
            for (int i = 0; i < metro.getStationCount(); ++i) {
                const StationInfo& s = metro.getStation(i);
                float sx = ox + s.mapX;
                float sy = oy + s.mapY;
                float dx = mx - sx;
                float dy = my - sy;
                if (dx * dx + dy * dy <= 24.f * 24.f) {
                    targetStation = i;
                    recomputeMetroPaths();
                    showBanner("Dijkstra re-routed to " + s.name +
                               " (Hazard Cost: " + std::to_string(activeRouteCost) + ")");
                    return;
                }
            }
        } else if (activeTab == TAB_SHOP) {
            ShopItem* items[12];
            int count = 0;
            shopBst.getAllAlphabetical(items, count, 12);
            for (int i = 0; i < count; ++i) {
                float by = 165.f + i * 74.f;
                if (mx >= TRACK_W + 25.f && mx <= WIN_W - 25.f && my >= by && my <= by + 60.f) {
                    buyShopItem(items[i]->name);
                    return;
                }
            }
        } else if (activeTab == TAB_HISTORY) {
            if (mx >= TRACK_W + 350.f && mx <= WIN_W - 25.f && my >= 364.f && my <= 394.f) {
                rangeFilterLast5 = !rangeFilterLast5;
                showBanner(rangeFilterLast5 ? "AVL Range Query: Last 5 RunIDs"
                                            : "AVL Range Query: All RunIDs");
            }
        }
    }

    void handleEvents() {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            } else if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouse->button == sf::Mouse::Button::Left) {
                    handleMouseClick(static_cast<float>(mouse->position.x),
                                     static_cast<float>(mouse->position.y));
                }
            } else if (const auto* txt = event->getIf<sf::Event::TextEntered>()) {
                if (typingLogin || state == STATE_LOGIN) {
                    char32_t c = txt->unicode;
                    if (c == 8) { // Backspace
                        if (!loginInput.empty()) loginInput.pop_back();
                        loginError = "";
                    } else if (c >= 32 && c < 127 && c != 13 && c != 10 && loginInput.size() < 12) {
                        if (c == ' ' && loginInput.empty()) continue;
                        loginInput.push_back(static_cast<char>(c));
                        loginError = "";
                    }
                }
            } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                auto code = key->code;

                // Handle Enter on Login screen
                if (state == STATE_LOGIN) {
                    if (code == sf::Keyboard::Key::Enter) {
                        submitLoginAndStart();
                    }
                    continue;
                }

                if (typingLogin) {
                    if (code == sf::Keyboard::Key::Enter) {
                        typingLogin = false;
                        switchOrCreateUser(loginInput);
                    } else if (code == sf::Keyboard::Key::Escape) {
                        typingLogin = false;
                        loginInput = currentUser;
                    }
                    continue;
                }

                if (code == sf::Keyboard::Key::Num1) activeTab = TAB_METRO;
                else if (code == sf::Keyboard::Key::Num2) activeTab = TAB_SHOP;
                else if (code == sf::Keyboard::Key::Num3) activeTab = TAB_HISTORY;
                else if (code == sf::Keyboard::Key::Num4) activeTab = TAB_MONITOR;

                if (state == STATE_GAMEOVER) {
                    if (code == sf::Keyboard::Key::Space || code == sf::Keyboard::Key::Enter) {
                        currentUser = "";
                        loginInput = "";
                        loginError = "";
                        typingLogin = true;
                        state = STATE_LOGIN;
                        showBanner("Enter player name for the next run!");
                    }
                } else if (state == STATE_CRASH_PROMPT) {
                    if (code == sf::Keyboard::Key::R) {
                        triggerStackRewind();
                    } else if (code == sf::Keyboard::Key::Enter || code == sf::Keyboard::Key::Space) {
                        finishRun();
                    }
                } else if (state == STATE_PLAYING) {
                    if ((code == sf::Keyboard::Key::Left || code == sf::Keyboard::Key::A) && playerLane > 0) {
                        playerLane--;
                    } else if ((code == sf::Keyboard::Key::Right || code == sf::Keyboard::Key::D) && playerLane < 2) {
                        playerLane++;
                    } else if ((code == sf::Keyboard::Key::Up || code == sf::Keyboard::Key::W) && jumpTimer <= 0.0f) {
                        jumpTimer = hasSneakers ? 0.85f : 0.60f;
                    } else if (code == sf::Keyboard::Key::Down || code == sf::Keyboard::Key::S) {
                        jumpTimer = 0.0f;
                    } else if (code == sf::Keyboard::Key::R) {
                        triggerStackRewind();
                    }
                }
            }
        }
    }

    void renderTrack() {
        drawRect(0.f, 0.f, static_cast<float>(TRACK_W), static_cast<float>(WIN_H), sf::Color(22, 25, 34));
        drawRect(75.f, 0.f, 450.f, static_cast<float>(WIN_H), sf::Color(35, 39, 52));

        // Scrolling rail ties & lane rails
        for (int lane = 0; lane < 3; ++lane) {
            float cx = laneCenterX(lane);
            for (float y = -60.f + trackScroll; y < WIN_H; y += 60.f) {
                drawRect(cx - 46.f, y, 92.f, 7.f, sf::Color(55, 58, 72));
            }
            drawRect(cx - 34.f, 0.f, 4.f, static_cast<float>(WIN_H), sf::Color(85, 92, 110));
            drawRect(cx + 30.f, 0.f, 4.f, static_cast<float>(WIN_H), sf::Color(85, 92, 110));
        }

        drawRect(223.f, 0.f, 4.f, static_cast<float>(WIN_H), sf::Color(235, 195, 52, 120));
        drawRect(373.f, 0.f, 4.f, static_cast<float>(WIN_H), sf::Color(235, 195, 52, 120));

        // Draw Entities from Custom Linked List
        for (EntityNode* curr = activeEntities.getHead(); curr != nullptr; curr = curr->next) {
            const Entity& e = curr->data;
            float cx = laneCenterX(e.lane);
            if (e.type == ENT_TRAIN) {
                drawRect(cx - 42.f, e.y, 84.f, e.height, sf::Color(195, 48, 56), sf::Color(255, 130, 120), 2.f);
                drawRect(cx - 32.f, e.y + 12.f, 64.f, e.height - 32.f, sf::Color(150, 32, 40));
                drawRect(cx - 30.f, e.y + e.height - 16.f, 18.f, 8.f, sf::Color(255, 240, 150));
                drawRect(cx + 12.f, e.y + e.height - 16.f, 18.f, 8.f, sf::Color(255, 240, 150));
            } else if (e.type == ENT_BARRIER) {
                drawRect(cx - 46.f, e.y, 92.f, e.height, sf::Color(235, 155, 30), sf::Color::White, 2.f);
                drawText("JUMP", cx - 22.f, e.y + 5.f, 14, sf::Color::Black);
            } else if (e.type == ENT_COIN) {
                sf::CircleShape c(13.f);
                c.setPosition({cx - 13.f, e.y});
                c.setFillColor(sf::Color(255, 215, 40));
                c.setOutlineColor(sf::Color(200, 130, 10));
                c.setOutlineThickness(2.f);
                window.draw(c);
                drawText("$", cx - 5.f, e.y + 3.f, 15, sf::Color(110, 60, 0));
            } else {
                sf::Color col = sf::Color::Cyan;
                std::string sym = "?";
                if (e.type == ENT_MAGNET)     { col = sf::Color(220, 70, 230); sym = "M"; }
                if (e.type == ENT_HOVERBOARD) { col = sf::Color(60, 220, 130); sym = "H"; }
                if (e.type == ENT_REWIND)     { col = sf::Color(80, 170, 255); sym = "R"; }
                if (e.type == ENT_JETPACK)    { col = sf::Color(255, 120, 40); sym = "J"; }
                sf::CircleShape p(17.f);
                p.setPosition({cx - 17.f, e.y});
                p.setFillColor(col);
                p.setOutlineColor(sf::Color::White);
                p.setOutlineThickness(2.f);
                window.draw(p);
                drawText(sym, cx - 6.f, e.y + 5.f, 18, sf::Color::Black);
            }
        }

        // Draw Player Runner
        bool jumping = (jumpTimer > 0.0f);
        bool jetpack = trackGrid.isBuffActive(BUFF_JETPACK);
        float radius = (jumping || jetpack) ? 26.f : 20.f;

        if (trackGrid.isBuffActive(BUFF_HOVERBOARD)) {
            drawRect(playerX - 28.f, playerY + 12.f, 56.f, 14.f, sf::Color(60, 235, 150));
        }

        sf::CircleShape runner(radius);
        runner.setPosition({playerX - radius, playerY - radius});
        if (jetpack) runner.setFillColor(sf::Color(255, 140, 40));
        else if (invulnTimer > 0.0f) runner.setFillColor(sf::Color(130, 220, 255));
        else runner.setFillColor(sf::Color(50, 210, 255));
        runner.setOutlineColor(sf::Color::White);
        runner.setOutlineThickness(3.f);
        window.draw(runner);
        drawText(jumping ? "AIR" : (jetpack ? "JET" : "RUN"), playerX - 16.f, playerY - 9.f, 13, sf::Color::Black);

        // Top HUD Strip on Track
        drawRect(0.f, 0.f, static_cast<float>(TRACK_W), 56.f, sf::Color(14, 17, 25, 235));
        drawText("SCORE: " + std::to_string(score), 16.f, 10.f, 20, sf::Color::White);
        drawText("COINS: " + std::to_string(runCoins), 195.f, 10.f, 20, sf::Color(255, 215, 60));
        drawText("REWIND[R]: " + std::to_string(rewindCharges), 345.f, 10.f, 18, sf::Color(110, 200, 255));
        drawText("STN: " + metro.getStation(currentStation).name, 16.f, 34.f, 14, sf::Color(100, 240, 170));
        drawText("SPD: " + std::to_string(static_cast<int>(speed)), 195.f, 34.f, 14, sf::Color(190, 195, 210));
        drawText("NEXT: " + (routeStepIdx + 1 < activeRouteLen ? metro.getStation(activeRoute[routeStepIdx + 1]).name : "ARRIVED"),
                 345.f, 34.f, 14, sf::Color(255, 200, 110));

        // Active Buff Array Indicators
        const char* bNames[3] = {"MAGNET", "BOARD", "JETPACK"};
        sf::Color bCols[3] = {sf::Color(220, 70, 230), sf::Color(60, 220, 130), sf::Color(255, 130, 40)};
        for (int i = 0; i < 3; ++i) {
            float t = trackGrid.getBuffTime(static_cast<BuffType>(i));
            float bx = 18.f + i * 190.f;
            drawRect(bx, WIN_H - 42.f, 178.f, 30.f, t > 0 ? bCols[i] : sf::Color(32, 36, 48), sf::Color(90, 95, 115), 1.f);
            std::ostringstream oss;
            oss << bNames[i] << ": " << (t > 0 ? std::to_string(static_cast<int>(t + 0.9f)) + "s" : "OFF");
            drawText(oss.str(), bx + 12.f, WIN_H - 35.f, 14, t > 0 ? sf::Color::Black : sf::Color(135, 140, 160));
        }

        // Overlays for Login / Crash Prompt / Game Over
        if (state == STATE_LOGIN) {
            drawRect(50.f, 150.f, 500.f, 395.f, sf::Color(15, 18, 28, 245), sf::Color(70, 200, 255), 2.5f);
            drawText("SUBWAY SURFERS: METRO ESCAPE", 92.f, 174.f, 24, sf::Color(70, 215, 255));
            drawText("Data Structures OEL - All 10 Custom DS", 118.f, 210.f, 15, sf::Color(190, 205, 225));

            drawText("Enter Your Player Name (Hash Table Login):", 110.f, 260.f, 16, sf::Color::White);
            drawRect(110.f, 292.f, 380.f, 44.f, sf::Color(26, 34, 52), sf::Color(90, 215, 255), 2.f);
            drawText(loginInput.empty() ? "Type name here..." : (loginInput + "_"),
                     124.f, 303.f, 20, loginInput.empty() ? sf::Color(120, 130, 155) : sf::Color(255, 230, 90));

            if (!loginError.empty()) {
                drawText(loginError, 110.f, 341.f, 13, sf::Color(255, 95, 95));
            } else {
                drawText("New names create a profile; returning names load stats.", 110.f, 341.f, 12, sf::Color(150, 165, 195));
            }

            // Start Run Button
            drawRect(185.f, 368.f, 230.f, 44.f, sf::Color(45, 175, 105), sf::Color::White, 1.5f);
            drawText("START RUN [ENTER]", 208.f, 380.f, 18, sf::Color::Black);

            // Controls Summary
            drawText("Controls:", 110.f, 434.f, 15, sf::Color(110, 220, 255));
            drawText("A / D or Left / Right : Switch Lanes", 110.f, 458.f, 14, sf::Color::White);
            drawText("W / Up : Jump Barriers    |    R : Stack Time-Rewind", 110.f, 482.f, 14, sf::Color::White);
            drawText("Click Metro Stations to run Dijkstra's Algorithm!", 110.f, 506.f, 14, sf::Color(110, 240, 170));
        } else if (state == STATE_CRASH_PROMPT) {
            drawRect(65.f, 240.f, 470.f, 175.f, sf::Color(45, 15, 20, 245), sf::Color(255, 90, 90), 3.f);
            drawText("TRAIN COLLISION DETECTED!", 130.f, 265.f, 24, sf::Color(255, 110, 110));
            drawText("Stack has " + std::to_string(rewindStack.size()) + " saved states.", 165.f, 305.f, 17, sf::Color::White);
            drawText("[R] Pop Stack & Rewind   |   [ENTER] End Run", 98.f, 355.f, 17, sf::Color(255, 225, 70));
        } else if (state == STATE_GAMEOVER) {
            drawRect(75.f, 225.f, 450.f, 220.f, sf::Color(18, 20, 30, 245), sf::Color(255, 190, 60), 2.f);
            drawText("RUN COMPLETE!", 205.f, 248.f, 26, sf::Color(255, 200, 60));
            drawText("Player: " + currentUser + "  |  Score: " + std::to_string(score), 130.f, 292.f, 17, sf::Color::White);
            drawText("Coins Collected: " + std::to_string(runCoins) + " (Added to Bank)", 130.f, 322.f, 15, sf::Color(255, 215, 70));
            drawText("Saved to AVL Tree & Max-Heap Leaderboard", 112.f, 352.f, 14, sf::Color(120, 235, 170));
            drawText("PRESS [SPACE] / [ENTER] FOR NEXT RUN", 115.f, 396.f, 17, sf::Color(80, 215, 255));
        }
    }

    void renderRightPanel() {
        float px = static_cast<float>(TRACK_W);
        float pw = static_cast<float>(WIN_W - TRACK_W);

        drawRect(px, 0.f, pw, static_cast<float>(WIN_H), sf::Color(16, 19, 27));
        drawRect(px, 0.f, 3.f, static_cast<float>(WIN_H), sf::Color(60, 70, 95));

        // Top Profile / Hash Table Login Bar
        PlayerProfile* prof = currentUser.empty() ? nullptr : profiles.find(currentUser);
        drawRect(px + 15.f, 12.f, 295.f, 36.f,
                 typingLogin ? sf::Color(35, 48, 72) : sf::Color(26, 31, 44),
                 typingLogin ? sf::Color(80, 210, 255) : sf::Color(70, 80, 105), 1.5f);

        std::string displayUser = currentUser.empty() ? "(Enter Name)" : currentUser;
        if (typingLogin && state != STATE_LOGIN) displayUser = loginInput + "_";
        drawText("USER (Hash): " + displayUser, px + 24.f, 21.f, 15, sf::Color::White);

        int bank = prof ? prof->bankCoins : 0;
        int best = prof ? prof->bestScore : 0;
        drawText("BANK: " + std::to_string(bank) + "c  |  BEST: " + std::to_string(best),
                 px + 325.f, 21.f, 15, sf::Color(255, 215, 70));

        // 4 Interactive DS Tabs
        const char* tabLabels[4] = {"[1] METRO", "[2] SHOP", "[3] AVL/TOP", "[4] DS LIVE"};
        for (int i = 0; i < 4; ++i) {
            bool sel = (static_cast<int>(activeTab) == i);
            drawRect(px + 15.f + i * 138.f, 62.f, 132.f, 34.f,
                     sel ? sf::Color(45, 125, 200) : sf::Color(28, 33, 46),
                     sel ? sf::Color(120, 220, 255) : sf::Color(65, 72, 95), 1.5f);
            drawText(tabLabels[i], px + 28.f + i * 138.f, 70.f, 14, sf::Color::White);
        }

        if (activeTab == TAB_METRO) renderMetroTab(px);
        else if (activeTab == TAB_SHOP) renderShopTab(px);
        else if (activeTab == TAB_HISTORY) renderHistoryTab(px);
        else renderMonitorTab(px);

        drawRect(px + 15.f, WIN_H - 46.f, pw - 30.f, 34.f, sf::Color(25, 32, 46), sf::Color(80, 180, 255), 1.f);
        drawText(statusBanner.empty() ? "Enter your player name on the left to log in & start!" : statusBanner,
                 px + 24.f, WIN_H - 37.f, 13, sf::Color(150, 235, 255));
    }

    void renderMetroTab(float px) {
        drawText("CITY SUBWAY GRAPH (Dijkstra Min-Heap + BFS Queue)", px + 18.f, 108.f, 15, sf::Color(110, 220, 255));
        float ox = px + 20.f;
        float oy = 115.f;
        drawRect(px + 18.f, 134.f, 540.f, 300.f, sf::Color(22, 26, 38), sf::Color(55, 65, 90), 1.5f);

        for (int u = 0; u < metro.getStationCount(); ++u) {
            const StationInfo& su = metro.getStation(u);
            for (EdgeNode* e = metro.getAdj(u); e != nullptr; e = e->next) {
                if (e->to < u) continue;
                const StationInfo& sv = metro.getStation(e->to);

                bool onRoute = false;
                for (int k = 0; k + 1 < activeRouteLen; ++k) {
                    if ((activeRoute[k] == u && activeRoute[k + 1] == e->to) ||
                        (activeRoute[k] == e->to && activeRoute[k + 1] == u)) {
                        onRoute = true;
                        break;
                    }
                }

                sf::Color col = onRoute ? sf::Color(60, 240, 220) : sf::Color(85, 95, 120);
                sf::Vertex line[2] = {
                    sf::Vertex{{ox + su.mapX, oy + su.mapY}, col},
                    sf::Vertex{{ox + sv.mapX, oy + sv.mapY}, col}
                };
                window.draw(line, 2, sf::PrimitiveType::Lines);

                float mx = (su.mapX + sv.mapX) * 0.5f;
                float my = (su.mapY + sv.mapY) * 0.5f;
                drawText(std::to_string(e->hazardWeight), ox + mx - 4.f, oy + my - 9.f, 13,
                         onRoute ? sf::Color(255, 230, 80) : sf::Color(150, 160, 185));
            }
        }

        for (int i = 0; i < metro.getStationCount(); ++i) {
            const StationInfo& s = metro.getStation(i);
            sf::Color fill = sf::Color(60, 75, 105);
            if (i == currentStation) fill = sf::Color(60, 230, 130);
            else if (i == targetStation) fill = sf::Color(255, 200, 50);
            else if (i == inspectorStation) fill = sf::Color(235, 65, 75);

            sf::CircleShape node(15.f);
            node.setPosition({ox + s.mapX - 15.f, oy + s.mapY - 15.f});
            node.setFillColor(fill);
            node.setOutlineColor(sf::Color::White);
            node.setOutlineThickness(2.f);
            window.draw(node);
            drawText(s.name, ox + s.mapX - 24.f, oy + s.mapY + 17.f, 12, sf::Color::White);
        }

        drawRect(px + 18.f, 448.f, 540.f, 210.f, sf::Color(22, 26, 38), sf::Color(55, 65, 90), 1.5f);
        drawText("Click any station above to re-run Dijkstra's Algorithm!", px + 30.f, 458.f, 14, sf::Color(255, 220, 80));

        std::string pathStr = "Safest Path: ";
        for (int i = 0; i < activeRouteLen; ++i) {
            pathStr += metro.getStation(activeRoute[i]).name;
            if (i + 1 < activeRouteLen) pathStr += " -> ";
        }
        drawText(pathStr, px + 30.f, 490.f, 14, sf::Color(70, 240, 220));
        drawText("Total Hazard Cost (Min-Heap Dijkstra): " + std::to_string(activeRouteCost),
                 px + 30.f, 520.f, 14, sf::Color::White);
        drawText("Inspector Distance (BFS Queue): " + std::to_string(inspectorHops) + " station hops",
                 px + 30.f, 548.f, 14, sf::Color(255, 115, 115));

        drawText("Legend:  [GREEN] Runner   [GOLD] Target Vault   [RED] Inspector",
                 px + 30.f, 588.f, 13, sf::Color(185, 195, 215));
        drawText("Edge numbers = police/hazard density. Reaching Target gives +200!",
                 px + 30.f, 614.f, 13, sf::Color(160, 175, 200));
    }

    void renderShopTab(float px) {
        drawText("GEAR SHOP (Plain BST - In-Order Alphabetical + Search)", px + 18.f, 110.f, 15, sf::Color(110, 220, 255));
        drawText("Click any card to run shopBst.search(name) and purchase/activate:", px + 18.f, 135.f, 13, sf::Color(185, 195, 215));

        ShopItem* items[12];
        int count = 0;
        shopBst.getAllAlphabetical(items, count, 12);

        for (int i = 0; i < count; ++i) {
            float by = 165.f + i * 74.f;
            drawRect(px + 25.f, by, 525.f, 60.f, sf::Color(26, 31, 46), sf::Color(75, 90, 125), 1.5f);
            drawText(items[i]->name + "  (Owned: " + std::to_string(items[i]->owned) + ")",
                     px + 40.f, by + 8.f, 16, sf::Color::White);
            drawText(items[i]->desc, px + 40.f, by + 32.f, 13, sf::Color(165, 175, 200));

            drawRect(px + 445.f, by + 13.f, 92.f, 34.f, sf::Color(45, 165, 95));
            drawText("BUY " + std::to_string(items[i]->cost) + "c", px + 458.f, by + 21.f, 14, sf::Color::Black);
        }
    }

    void renderHistoryTab(float px) {
        drawText("TOP-5 LEADERBOARD (Custom Max-Heap)", px + 18.f, 108.f, 15, sf::Color(255, 215, 70));
        drawRect(px + 18.f, 132.f, 540.f, 215.f, sf::Color(22, 26, 38), sf::Color(60, 70, 95), 1.5f);

        LeaderEntry top5[5];
        int topCount = 0;
        leaderboard.getTopK(5, top5, topCount);
        drawText("#    Player        Score     RunID", px + 34.f, 142.f, 14, sf::Color(150, 165, 195));
        if (topCount == 0) {
            drawText("No runs recorded yet. Finish a run to rank in Max-Heap.",
                     px + 34.f, 180.f, 14, sf::Color(140, 150, 175));
        } else {
            for (int i = 0; i < topCount; ++i) {
                std::ostringstream oss;
                oss << (i + 1) << ".   " << top5[i].player;
                while (oss.str().size() < 18) oss << ' ';
                oss << top5[i].score;
                while (oss.str().size() < 28) oss << ' ';
                oss << "#" << top5[i].runId;
                drawText(oss.str(), px + 34.f, 172.f + i * 32.f, 15,
                         i == 0 ? sf::Color(255, 220, 70) : sf::Color::White);
            }
        }

        drawText("RUN LEDGER (AVL Tree - Sequential RunIDs)", px + 18.f, 368.f, 15, sf::Color(110, 235, 180));
        drawRect(px + 350.f, 364.f, 205.f, 30.f, sf::Color(45, 110, 175), sf::Color(120, 210, 255), 1.f);
        drawText(rangeFilterLast5 ? "Filter: Last 5 [Toggle]" : "Filter: All [Toggle]",
                 px + 362.f, 371.f, 13, sf::Color::White);

        drawRect(px + 18.f, 400.f, 540.f, 258.f, sf::Color(22, 26, 38), sf::Color(60, 70, 95), 1.5f);
        drawText("Nodes: " + std::to_string(runHistory.size()) +
                 "  |  AVL Height: " + std::to_string(runHistory.getTreeHeight()) +
                 "  |  Rotations: " + std::to_string(runHistory.getRotationCount()),
                 px + 30.f, 410.f, 14, sf::Color(255, 200, 90));

        RunRecord records[20];
        int rCount = 0;
        int lowId = rangeFilterLast5 ? (nextRunId - 5) : 1;
        if (lowId < 1) lowId = 1;
        runHistory.rangeQuery(lowId, nextRunId, records, rCount, 8);

        if (rCount == 0) {
            drawText("No runs logged yet. Finish a run to insert into AVL Tree.",
                     px + 30.f, 448.f, 14, sf::Color(140, 150, 175));
        } else {
            for (int i = 0; i < rCount; ++i) {
                std::ostringstream oss;
                oss << "Run #" << records[i].runId << " | " << records[i].player
                    << " | Sc:" << records[i].score << " | " << records[i].coins
                    << "c | " << records[i].endStation;
                drawText(oss.str(), px + 30.f, 442.f + i * 26.f, 14, sf::Color::White);
            }
        }
    }

    void renderMonitorTab(float px) {
        drawText("LIVE DATA STRUCTURES TELEMETRY", px + 18.f, 108.f, 15, sf::Color(110, 220, 255));

        drawRect(px + 18.f, 134.f, 540.f, 92.f, sf::Color(22, 26, 38), sf::Color(60, 70, 95), 1.5f);
        drawText("5. Binary Tree Director (Last Decision Path):", px + 30.f, 144.f, 14, sf::Color(255, 215, 80));
        drawText(lastDirectorTrace.empty() ? "Start a run to trace decisions..." : lastDirectorTrace,
                 px + 30.f, 174.f, 13, sf::Color(120, 240, 180));

        drawRect(px + 18.f, 240.f, 330.f, 225.f, sf::Color(22, 26, 38), sf::Color(60, 70, 95), 1.5f);
        WavePattern nextW;
        bool hasNext = waveQueue.peek(nextW);
        int usedB = 0, maxC = 0;
        profiles.getStats(usedB, maxC);

        drawText("2. Linked List Entities: " + std::to_string(activeEntities.size()), px + 30.f, 254.f, 14, sf::Color::White);
        drawText("3. Stack Rewind Frames:  " + std::to_string(rewindStack.size()), px + 30.f, 286.f, 14, sf::Color(110, 200, 255));
        drawText("4. Queue Pending Waves:  " + std::to_string(waveQueue.size()), px + 30.f, 318.f, 14, sf::Color::White);
        drawText("   Next Wave: " + (hasNext ? nextW.label : "None"), px + 30.f, 344.f, 13, sf::Color(180, 195, 220));
        drawText("7. AVL Tree Height:      " + std::to_string(runHistory.getTreeHeight()) +
                 " (Rot: " + std::to_string(runHistory.getRotationCount()) + ")", px + 30.f, 376.f, 14, sf::Color(120, 240, 180));
        drawText("9. Hash Table Profiles:  " + std::to_string(profiles.size()) + "/" + std::to_string(profiles.capacity()),
                 px + 30.f, 408.f, 14, sf::Color(255, 190, 95));
        drawText("   Used Buckets: " + std::to_string(usedB) + "  Max Chain: " + std::to_string(maxC),
                 px + 30.f, 434.f, 13, sf::Color(180, 195, 220));

        drawRect(px + 362.f, 240.f, 196.f, 225.f, sf::Color(22, 26, 38), sf::Color(60, 70, 95), 1.5f);
        drawText("1. Array[12][3] Grid", px + 378.f, 250.f, 13, sf::Color(255, 215, 80));
        for (int r = 0; r < TrackGrid::ROWS; ++r) {
            for (int c = 0; c < TrackGrid::LANES; ++c) {
                int v = trackGrid.getCell(r, c);
                sf::Color cellCol = sf::Color(35, 40, 54);
                if (v == ENT_TRAIN) cellCol = sf::Color(210, 55, 60);
                else if (v == ENT_BARRIER) cellCol = sf::Color(235, 160, 35);
                else if (v == ENT_COIN) cellCol = sf::Color(255, 220, 50);
                else if (v >= ENT_MAGNET) cellCol = sf::Color(70, 225, 255);
                drawRect(px + 382.f + c * 52.f, 276.f + r * 15.f, 44.f, 12.f, cellCol);
            }
        }

        drawRect(px + 18.f, 478.f, 540.f, 180.f, sf::Color(22, 26, 38), sf::Color(60, 70, 95), 1.5f);
        drawText("Live Integration Loop:", px + 30.f, 490.f, 15, sf::Color(110, 220, 255));
        drawText("1. HashTable resolves User Profile & Station IDs in O(1).", px + 30.f, 520.f, 13, sf::Color::White);
        drawText("2. Binary Tree Director picks wave -> pushes to FIFO Queue.", px + 30.f, 544.f, 13, sf::Color::White);
        drawText("3. Queue spawns into Linked List -> updates 12x3 Array Grid.", px + 30.f, 568.f, 13, sf::Color::White);
        drawText("4. Stack rewinds crashes; Graph+MinHeap routes to Vault.", px + 30.f, 592.f, 13, sf::Color::White);
        drawText("5. Game Over logs sequential RunID to AVL + Top-5 MaxHeap.", px + 30.f, 616.f, 13, sf::Color::White);
    }

public:
    SubwayGame()
        : window(sf::VideoMode({WIN_W, WIN_H}), "Subway Surfers: Metro Escape (C++ Data Structures OEL)"),
          state(STATE_LOGIN), activeTab(TAB_METRO), typingLogin(true),
          playerLane(1), playerX(300.f), playerY(560.f), jumpTimer(0.f),
          invulnTimer(0.f), speed(290.f), distance(0.f), trackScroll(0.f),
          score(0), runCoins(0), rewindCharges(1), hasSneakers(false),
          nextEntityId(1), nextRunId(1), spawnTimer(0.8f), snapshotTimer(0.f),
          stationProgress(0.f), currentStation(0), targetStation(7),
          inspectorStation(3), activeRouteLen(0), activeRouteCost(0),
          routeStepIdx(0), inspectorHops(0), bannerTimer(0.f), rangeFilterLast5(false) {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        window.setFramerateLimit(60);
        initFont();
        initWorldData();
    }

    void run() {
        sf::Clock clock;
        while (window.isOpen()) {
            float dt = clock.restart().asSeconds();
            if (dt > 0.05f) dt = 0.05f;

            handleEvents();
            updateGameplay(dt);

            window.clear(sf::Color(15, 18, 25));
            renderTrack();
            renderRightPanel();
            window.display();
        }
    }
};