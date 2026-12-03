#pragma once
#include <string>
#include "LinearDS.h"

// ============================================================
// 5. BINARY TREE (Non-BST): Dynamic Difficulty & Loot Director
//    Hierarchical yes/no decision tree (NOT ordered by key)
// ============================================================
struct DecisionNode {
    std::string question;
    int ruleId;         // 0 = leaf, 1..5 = condition checks
    int leafWaveCode;   // Used only at leaf nodes
    DecisionNode* yesBranch;
    DecisionNode* noBranch;

    DecisionNode(const std::string& q, int rule, int waveCode = 0)
        : question(q), ruleId(rule), leafWaveCode(waveCode),
          yesBranch(nullptr), noBranch(nullptr) {}
};

class DirectorBinaryTree {
private:
    DecisionNode* root;

    void destroy(DecisionNode* node) {
        if (!node) return;
        destroy(node->yesBranch);
        destroy(node->noBranch);
        delete node;
    }

public:
    DirectorBinaryTree() {
        // Root: Is speed high (>= 380)?
        root = new DecisionNode("Speed>=380?", 1);

        // YES subtree (High Speed)
        root->yesBranch = new DecisionNode("Rewinds==0?", 2);
        root->yesBranch->yesBranch = new DecisionNode("Rescue Corridor", 0, 1);
        root->yesBranch->noBranch  = new DecisionNode("HasHoverboard?", 3);
        root->yesBranch->noBranch->yesBranch = new DecisionNode("Double Express", 0, 2);
        root->yesBranch->noBranch->noBranch  = new DecisionNode("Fast Slalom+Board", 0, 3);

        // NO subtree (Low/Medium Speed)
        root->noBranch = new DecisionNode("HasMagnet?", 4);
        root->noBranch->yesBranch = new DecisionNode("Coin Bonanza", 0, 4);
        root->noBranch->noBranch  = new DecisionNode("Coins<15?", 5);
        root->noBranch->noBranch->yesBranch = new DecisionNode("Magnet+Coins", 0, 5);
        root->noBranch->noBranch->noBranch  = new DecisionNode("Classic Mix", 0, 6);
    }

    ~DirectorBinaryTree() { destroy(root); }

    DirectorBinaryTree(const DirectorBinaryTree&) = delete;
    DirectorBinaryTree& operator=(const DirectorBinaryTree&) = delete;

    // Traverses the binary decision tree based on live player state
    WavePattern decideNextWave(float speed, int rewinds, bool hasHoverboard,
                               bool hasMagnet, int coins, int rngSeed,
                               std::string& outTrace) const {
        DecisionNode* curr = root;
        outTrace = "";

        while (curr && curr->ruleId != 0) {
            bool cond = false;
            if (curr->ruleId == 1) cond = (speed >= 380.0f);
            else if (curr->ruleId == 2) cond = (rewinds == 0);
            else if (curr->ruleId == 3) cond = hasHoverboard;
            else if (curr->ruleId == 4) cond = hasMagnet;
            else if (curr->ruleId == 5) cond = (coins < 15);

            outTrace += curr->question + (cond ? "[Y] -> " : "[N] -> ");
            curr = cond ? curr->yesBranch : curr->noBranch;
        }

        int code = curr ? curr->leafWaveCode : 6;
        if (curr) outTrace += curr->question;

        WavePattern w;
        w.lanes[0] = 0; w.lanes[1] = 0; w.lanes[2] = 0;
        int safeLane = rngSeed % 3;
        int other1 = (safeLane + 1) % 3;
        int other2 = (safeLane + 2) % 3;

        switch (code) {
            case 1: // Rescue Corridor (Safe + Rewind)
                w.label = "Rescue+Rewind";
                w.lanes[safeLane] = ENT_REWIND;
                w.lanes[other1]   = ENT_BARRIER;
                w.lanes[other2]   = ENT_COIN;
                break;
            case 2: // Double Express Trains
                w.label = "DoubleExpress";
                w.lanes[safeLane] = ENT_COIN;
                w.lanes[other1]   = ENT_TRAIN;
                w.lanes[other2]   = ENT_TRAIN;
                break;
            case 3: // Fast Slalom + Hoverboard
                w.label = "Slalom+Board";
                w.lanes[safeLane] = ENT_HOVERBOARD;
                w.lanes[other1]   = ENT_TRAIN;
                w.lanes[other2]   = ENT_BARRIER;
                break;
            case 4: // Coin Bonanza
                w.label = "CoinBonanza";
                w.lanes[safeLane] = ENT_COIN;
                w.lanes[other1]   = ENT_COIN;
                w.lanes[other2]   = ENT_TRAIN;
                break;
            case 5: // Magnet + Coins
                w.label = "Magnet+Loot";
                w.lanes[safeLane] = ENT_MAGNET;
                w.lanes[other1]   = ENT_COIN;
                w.lanes[other2]   = ENT_BARRIER;
                break;
            default: // Classic Mix (chance for Jetpack)
                w.label = (rngSeed % 4 == 0) ? "Jetpack+Train" : "ClassicMix";
                w.lanes[safeLane] = (rngSeed % 4 == 0) ? ENT_JETPACK : ENT_COIN;
                w.lanes[other1]   = ENT_TRAIN;
                w.lanes[other2]   = ENT_BARRIER;
                break;
        }
        return w;
    }
};

// ============================================================
// 6. BINARY SEARCH TREE (Plain BST): Static Gear Shop Catalog
//    Small, rarely-modified catalog ordered alphabetically by name
// ============================================================
struct ShopItem {
    std::string name;
    std::string desc;
    int cost;
    int owned;
};

struct ShopBSTNode {
    ShopItem item;
    ShopBSTNode* left;
    ShopBSTNode* right;
    ShopBSTNode(const ShopItem& it) : item(it), left(nullptr), right(nullptr) {}
};

class ShopBST {
private:
    ShopBSTNode* root;

    ShopBSTNode* insertRec(ShopBSTNode* node, const ShopItem& it) {
        if (!node) return new ShopBSTNode(it);
        if (it.name < node->item.name) node->left = insertRec(node->left, it);
        else if (it.name > node->item.name) node->right = insertRec(node->right, it);
        return node;
    }

    ShopItem* searchRec(ShopBSTNode* node, const std::string& name) const {
        if (!node) return nullptr;
        if (name == node->item.name) return &node->item;
        if (name < node->item.name) return searchRec(node->left, name);
        return searchRec(node->right, name);
    }

    void inOrderRec(ShopBSTNode* node, ShopItem** outArr, int& count, int maxCount) const {
        if (!node || count >= maxCount) return;
        inOrderRec(node->left, outArr, count, maxCount);
        if (count < maxCount) outArr[count++] = &node->item;
        inOrderRec(node->right, outArr, count, maxCount);
    }

    void destroy(ShopBSTNode* node) {
        if (!node) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    ShopBST() : root(nullptr) {}
    ~ShopBST() { destroy(root); }

    ShopBST(const ShopBST&) = delete;
    ShopBST& operator=(const ShopBST&) = delete;

    void insert(const ShopItem& it) { root = insertRec(root, it); }
    ShopItem* search(const std::string& name) const { return searchRec(root, name); }

    void getAllAlphabetical(ShopItem** outArr, int& count, int maxCount) const {
        count = 0;
        inOrderRec(root, outArr, count, maxCount);
    }
};

// ============================================================
// 7. AVL TREE: Sequential Run History Ledger (Key = Auto-Increment RunID)
//    Strictly increasing keys would degenerate a plain BST to O(n).
//    AVL rotations guarantee O(log n) search and range queries.
// ============================================================
struct RunRecord {
    int runId;
    std::string player;
    int score;
    int coins;
    std::string endStation;
};

struct AVLNode {
    RunRecord data;
    AVLNode* left;
    AVLNode* right;
    int height;

    AVLNode(const RunRecord& r) : data(r), left(nullptr), right(nullptr), height(1) {}
};

class RunAVLTree {
private:
    AVLNode* root;
    int nodeCount;
    int totalRotations;

    int maxInt(int a, int b) const { return (a > b) ? a : b; }
    int getH(AVLNode* n) const { return n ? n->height : 0; }
    int getBalance(AVLNode* n) const { return n ? getH(n->left) - getH(n->right) : 0; }

    AVLNode* rightRotate(AVLNode* y) {
        AVLNode* x = y->left;
        AVLNode* T2 = x->right;
        x->right = y;
        y->left = T2;
        y->height = 1 + maxInt(getH(y->left), getH(y->right));
        x->height = 1 + maxInt(getH(x->left), getH(x->right));
        totalRotations++;
        return x;
    }

    AVLNode* leftRotate(AVLNode* x) {
        AVLNode* y = x->right;
        AVLNode* T2 = y->left;
        y->left = x;
        x->right = T2;
        x->height = 1 + maxInt(getH(x->left), getH(x->right));
        y->height = 1 + maxInt(getH(y->left), getH(y->right));
        totalRotations++;
        return y;
    }

    AVLNode* insertRec(AVLNode* node, const RunRecord& r) {
        if (!node) {
            nodeCount++;
            return new AVLNode(r);
        }
        if (r.runId < node->data.runId) node->left = insertRec(node->left, r);
        else if (r.runId > node->data.runId) node->right = insertRec(node->right, r);
        else return node;

        node->height = 1 + maxInt(getH(node->left), getH(node->right));
        int bf = getBalance(node);

        // LL
        if (bf > 1 && r.runId < node->left->data.runId)
            return rightRotate(node);
        // RR
        if (bf < -1 && r.runId > node->right->data.runId)
            return leftRotate(node);
        // LR
        if (bf > 1 && r.runId > node->left->data.runId) {
            node->left = leftRotate(node->left);
            return rightRotate(node);
        }
        // RL
        if (bf < -1 && r.runId < node->right->data.runId) {
            node->right = rightRotate(node->right);
            return leftRotate(node);
        }
        return node;
    }

    const RunRecord* searchRec(AVLNode* node, int id) const {
        if (!node) return nullptr;
        if (id == node->data.runId) return &node->data;
        if (id < node->data.runId) return searchRec(node->left, id);
        return searchRec(node->right, id);
    }

    void rangeQueryRec(AVLNode* node, int lowId, int highId,
                       RunRecord* outArr, int& count, int maxCount) const {
        if (!node || count >= maxCount) return;
        if (node->data.runId > lowId)
            rangeQueryRec(node->left, lowId, highId, outArr, count, maxCount);
        if (node->data.runId >= lowId && node->data.runId <= highId && count < maxCount)
            outArr[count++] = node->data;
        if (node->data.runId < highId)
            rangeQueryRec(node->right, lowId, highId, outArr, count, maxCount);
    }

    void destroy(AVLNode* node) {
        if (!node) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    RunAVLTree() : root(nullptr), nodeCount(0), totalRotations(0) {}
    ~RunAVLTree() { destroy(root); }

    RunAVLTree(const RunAVLTree&) = delete;
    RunAVLTree& operator=(const RunAVLTree&) = delete;

    void insert(const RunRecord& r) { root = insertRec(root, r); }
    const RunRecord* search(int runId) const { return searchRec(root, runId); }

    void rangeQuery(int lowId, int highId, RunRecord* outArr, int& count, int maxCount) const {
        count = 0;
        rangeQueryRec(root, lowId, highId, outArr, count, maxCount);
    }

    int getTreeHeight() const { return getH(root); }
    int size() const { return nodeCount; }
    int getRotationCount() const { return totalRotations; }
};