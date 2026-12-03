#pragma once
#include <string>

enum EntityType {
    ENT_TRAIN = 1,
    ENT_BARRIER = 2,
    ENT_COIN = 3,
    ENT_MAGNET = 4,
    ENT_HOVERBOARD = 5,
    ENT_REWIND = 6,
    ENT_JETPACK = 7
};

enum BuffType {
    BUFF_MAGNET = 0,
    BUFF_HOVERBOARD = 1,
    BUFF_JETPACK = 2
};

struct Entity {
    int id;
    EntityType type;
    int lane;       // 0 = Left, 1 = Center, 2 = Right
    float y;
    float height;
};

struct WavePattern {
    int lanes[3];   // EntityType or 0 for empty (never all 3 lethal)
    std::string label;
};

struct PlayerSnapshot {
    int lane;
    int score;
    int coins;
    float distance;
    float speed;
    int currentStation;
};

// ============================================================
// 1. ARRAY: Fixed 3-lane occupancy grid + fixed 3-slot buffs
// ============================================================
class TrackGrid {
public:
    static const int ROWS = 12;
    static const int LANES = 3;

private:
    int cells[ROWS][LANES];
    float buffTimers[3]; // 0: Magnet, 1: Hoverboard, 2: Jetpack

public:
    TrackGrid() {
        clearGrid();
        clearBuffs();
    }

    void clearGrid() {
        for (int r = 0; r < ROWS; ++r)
            for (int c = 0; c < LANES; ++c)
                cells[r][c] = 0;
    }

    void clearBuffs() {
        for (int i = 0; i < 3; ++i) buffTimers[i] = 0.0f;
    }

    void setCell(int row, int lane, int val) {
        if (row >= 0 && row < ROWS && lane >= 0 && lane < LANES)
            cells[row][lane] = val;
    }

    int getCell(int row, int lane) const {
        if (row >= 0 && row < ROWS && lane >= 0 && lane < LANES)
            return cells[row][lane];
        return 0;
    }

    void activateBuff(BuffType b, float duration) {
        buffTimers[static_cast<int>(b)] = duration;
    }

    void clearBuff(BuffType b) {
        buffTimers[static_cast<int>(b)] = 0.0f;
    }

    bool isBuffActive(BuffType b) const {
        return buffTimers[static_cast<int>(b)] > 0.0f;
    }

    float getBuffTime(BuffType b) const {
        return buffTimers[static_cast<int>(b)];
    }

    void updateBuffs(float dt) {
        for (int i = 0; i < 3; ++i) {
            if (buffTimers[i] > 0.0f) {
                buffTimers[i] -= dt;
                if (buffTimers[i] < 0.0f) buffTimers[i] = 0.0f;
            }
        }
    }
};

// ============================================================
// 2. LINKED LIST: Dynamic active track entities (mid-list delete)
// ============================================================
struct EntityNode {
    Entity data;
    EntityNode* next;
    EntityNode(const Entity& e) : data(e), next(nullptr) {}
};

class EntityList {
private:
    EntityNode* head;
    int count;

public:
    EntityList() : head(nullptr), count(0) {}
    ~EntityList() { clear(); }

    EntityList(const EntityList&) = delete;
    EntityList& operator=(const EntityList&) = delete;

    void pushFront(const Entity& e) {
        EntityNode* node = new EntityNode(e);
        node->next = head;
        head = node;
        count++;
    }

    // Genuine O(1) node unlinking when prev pointer is known (used in Magnet/Hoverboard)
    void removeNode(EntityNode* prev, EntityNode* curr) {
        if (!curr) return;
        if (prev == nullptr) {
            head = curr->next;
        } else {
            prev->next = curr->next;
        }
        delete curr;
        count--;
    }

    void clear() {
        EntityNode* curr = head;
        while (curr) {
            EntityNode* nxt = curr->next;
            delete curr;
            curr = nxt;
        }
        head = nullptr;
        count = 0;
    }

    EntityNode* getHead() const { return head; }
    int size() const { return count; }
};

// ============================================================
// 3. STACK: LIFO Time-Rewind ("Second Chance") Snapshots
// ============================================================
struct StackNode {
    PlayerSnapshot data;
    StackNode* next;
    StackNode(const PlayerSnapshot& s) : data(s), next(nullptr) {}
};

class StateStack {
private:
    StackNode* topNode;
    int count;

public:
    StateStack() : topNode(nullptr), count(0) {}
    ~StateStack() { clear(); }

    StateStack(const StateStack&) = delete;
    StateStack& operator=(const StateStack&) = delete;

    void push(const PlayerSnapshot& snap) {
        StackNode* node = new StackNode(snap);
        node->next = topNode;
        topNode = node;
        count++;
    }

    bool pop(PlayerSnapshot& out) {
        if (!topNode) return false;
        StackNode* temp = topNode;
        out = temp->data;
        topNode = topNode->next;
        delete temp;
        count--;
        return true;
    }

    bool isEmpty() const { return topNode == nullptr; }
    int size() const { return count; }

    void clear() {
        while (topNode) {
            StackNode* temp = topNode;
            topNode = topNode->next;
            delete temp;
        }
        count = 0;
    }
};

// ============================================================
// 4. QUEUE: FIFO Wave Spawner & BFS Graph Traversal Queue
// ============================================================
template <typename T>
class SimpleQueue {
private:
    struct QNode {
        T data;
        QNode* next;
        QNode(const T& d) : data(d), next(nullptr) {}
    };

    QNode* frontNode;
    QNode* rearNode;
    int count;

public:
    SimpleQueue() : frontNode(nullptr), rearNode(nullptr), count(0) {}
    ~SimpleQueue() { clear(); }

    SimpleQueue(const SimpleQueue&) = delete;
    SimpleQueue& operator=(const SimpleQueue&) = delete;

    void enqueue(const T& val) {
        QNode* node = new QNode(val);
        if (!rearNode) {
            frontNode = rearNode = node;
        } else {
            rearNode->next = node;
            rearNode = node;
        }
        count++;
    }

    bool dequeue(T& out) {
        if (!frontNode) return false;
        QNode* temp = frontNode;
        out = temp->data;
        frontNode = frontNode->next;
        if (!frontNode) rearNode = nullptr;
        delete temp;
        count--;
        return true;
    }

    bool peek(T& out) const {
        if (!frontNode) return false;
        out = frontNode->data;
        return true;
    }

    bool isEmpty() const { return frontNode == nullptr; }
    int size() const { return count; }

    void clear() {
        T dummy;
        while (dequeue(dummy)) {}
    }
};