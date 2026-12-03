#pragma once
#include <string>
#include "LinearDS.h"

// ============================================================
// 8. HEAP (Min-Heap for Dijkstra + Max-Heap for Top-K Leaderboard)
// ============================================================
struct DistNode {
    int dist;
    int vertex;
};

class MinHeap {
private:
    static const int MAX_CAP = 256;
    DistNode arr[MAX_CAP];
    int heapSize;

    void swapNode(DistNode& a, DistNode& b) {
        DistNode t = a; a = b; b = t;
    }

    void siftUp(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (arr[i].dist < arr[p].dist) {
                swapNode(arr[i], arr[p]);
                i = p;
            } else break;
        }
    }

    void siftDown(int i) {
        while (true) {
            int l = 2 * i + 1;
            int r = 2 * i + 2;
            int smallest = i;
            if (l < heapSize && arr[l].dist < arr[smallest].dist) smallest = l;
            if (r < heapSize && arr[r].dist < arr[smallest].dist) smallest = r;
            if (smallest != i) {
                swapNode(arr[i], arr[smallest]);
                i = smallest;
            } else break;
        }
    }

public:
    MinHeap() : heapSize(0) {}

    bool isEmpty() const { return heapSize == 0; }

    void push(int dist, int vertex) {
        if (heapSize >= MAX_CAP) return;
        arr[heapSize] = {dist, vertex};
        siftUp(heapSize);
        heapSize++;
    }

    DistNode pop() {
        DistNode top = arr[0];
        heapSize--;
        if (heapSize > 0) {
            arr[0] = arr[heapSize];
            siftDown(0);
        }
        return top;
    }
};

struct LeaderEntry {
    int score;
    int runId;
    std::string player;
};

class MaxHeap {
private:
    static const int MAX_CAP = 256;
    LeaderEntry arr[MAX_CAP];
    int heapSize;

    void swapEntry(LeaderEntry& a, LeaderEntry& b) {
        LeaderEntry t = a; a = b; b = t;
    }

    void siftUp(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (arr[i].score > arr[p].score) {
                swapEntry(arr[i], arr[p]);
                i = p;
            } else break;
        }
    }

    void siftDown(int i) {
        while (true) {
            int l = 2 * i + 1;
            int r = 2 * i + 2;
            int largest = i;
            if (l < heapSize && arr[l].score > arr[largest].score) largest = l;
            if (r < heapSize && arr[r].score > arr[largest].score) largest = r;
            if (largest != i) {
                swapEntry(arr[i], arr[largest]);
                i = largest;
            } else break;
        }
    }

public:
    MaxHeap() : heapSize(0) {}

    void push(const LeaderEntry& e) {
        if (heapSize >= MAX_CAP) return;
        arr[heapSize] = e;
        siftUp(heapSize);
        heapSize++;
    }

    LeaderEntry pop() {
        LeaderEntry top = arr[0];
        heapSize--;
        if (heapSize > 0) {
            arr[0] = arr[heapSize];
            siftDown(0);
        }
        return top;
    }

    bool isEmpty() const { return heapSize == 0; }
    int size() const { return heapSize; }

    // Extracts Top-K in O(k log n) without losing heap data
    void getTopK(int k, LeaderEntry* outArr, int& outCount) {
        outCount = 0;
        while (outCount < k && !isEmpty()) {
            outArr[outCount++] = pop();
        }
        for (int i = 0; i < outCount; ++i) {
            push(outArr[i]);
        }
    }
};

// ============================================================
// 9. HASHING: Separate Chaining Hash Table (O(1) avg lookup)
//    Used for: Username -> PlayerProfile & StationName -> VertexID
// ============================================================
template <typename V>
class HashTable {
private:
    static const int TABLE_SIZE = 31; // Prime size to reduce clustering

    struct HashNode {
        std::string key;
        V value;
        HashNode* next;
        HashNode(const std::string& k, const V& v) : key(k), value(v), next(nullptr) {}
    };

    HashNode* buckets[TABLE_SIZE];
    int totalItems;

    int hashFunc(const std::string& key) const {
        unsigned long h = 0;
        for (size_t i = 0; i < key.size(); ++i) {
            h = (h * 31 + static_cast<unsigned char>(key[i])) % TABLE_SIZE;
        }
        return static_cast<int>(h);
    }

public:
    HashTable() : totalItems(0) {
        for (int i = 0; i < TABLE_SIZE; ++i) buckets[i] = nullptr;
    }

    ~HashTable() {
        for (int i = 0; i < TABLE_SIZE; ++i) {
            HashNode* curr = buckets[i];
            while (curr) {
                HashNode* nxt = curr->next;
                delete curr;
                curr = nxt;
            }
        }
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Inserts or updates; returns true if new key inserted, false if updated
    bool insert(const std::string& key, const V& val) {
        int idx = hashFunc(key);
        HashNode* curr = buckets[idx];
        while (curr) {
            if (curr->key == key) {
                curr->value = val;
                return false;
            }
            curr = curr->next;
        }
        HashNode* node = new HashNode(key, val);
        node->next = buckets[idx];
        buckets[idx] = node;
        totalItems++;
        return true;
    }

    V* find(const std::string& key) const {
        int idx = hashFunc(key);
        HashNode* curr = buckets[idx];
        while (curr) {
            if (curr->key == key) return &curr->value;
            curr = curr->next;
        }
        return nullptr;
    }

    int size() const { return totalItems; }
    int capacity() const { return TABLE_SIZE; }

    void getStats(int& usedBuckets, int& maxChainLen) const {
        usedBuckets = 0;
        maxChainLen = 0;
        for (int i = 0; i < TABLE_SIZE; ++i) {
            int chain = 0;
            HashNode* curr = buckets[i];
            if (curr) usedBuckets++;
            while (curr) {
                chain++;
                curr = curr->next;
            }
            if (chain > maxChainLen) maxChainLen = chain;
        }
    }
};

// ============================================================
// 10. GRAPH: City Subway Station Network (Adjacency List)
//     Runs Dijkstra (using MinHeap) for safest route to Vault
//     Runs BFS (using SimpleQueue) for Inspector pursuit hops
// ============================================================
struct StationInfo {
    std::string name;
    float mapX; // Relative to right panel
    float mapY;
};

struct EdgeNode {
    int to;
    int hazardWeight;
    EdgeNode* next;
    EdgeNode(int t, int w) : to(t), hazardWeight(w), next(nullptr) {}
};

class MetroGraph {
public:
    static const int MAX_STATIONS = 8;

private:
    StationInfo stations[MAX_STATIONS];
    EdgeNode* adj[MAX_STATIONS];
    int numStations;
    HashTable<int> nameToId; // Integration: Hashing resolves Station Name -> Vertex ID

public:
    MetroGraph() : numStations(0) {
        for (int i = 0; i < MAX_STATIONS; ++i) adj[i] = nullptr;
    }

    ~MetroGraph() {
        for (int i = 0; i < MAX_STATIONS; ++i) {
            EdgeNode* curr = adj[i];
            while (curr) {
                EdgeNode* nxt = curr->next;
                delete curr;
                curr = nxt;
            }
        }
    }

    MetroGraph(const MetroGraph&) = delete;
    MetroGraph& operator=(const MetroGraph&) = delete;

    int addStation(const std::string& name, float x, float y) {
        if (numStations >= MAX_STATIONS) return -1;
        int id = numStations++;
        stations[id] = {name, x, y};
        nameToId.insert(name, id);
        return id;
    }

    void addRail(const std::string& fromName, const std::string& toName, int hazard) {
        int* u = nameToId.find(fromName);
        int* v = nameToId.find(toName);
        if (!u || !v) return;

        EdgeNode* e1 = new EdgeNode(*v, hazard);
        e1->next = adj[*u];
        adj[*u] = e1;

        EdgeNode* e2 = new EdgeNode(*u, hazard);
        e2->next = adj[*v];
        adj[*v] = e2;
    }

    int lookupStationId(const std::string& name) const {
        int* id = nameToId.find(name);
        return id ? *id : -1;
    }

    int getStationCount() const { return numStations; }
    const StationInfo& getStation(int id) const { return stations[id]; }
    EdgeNode* getAdj(int id) const { return adj[id]; }

    // Dijkstra's Shortest/Safest Path powered by our custom MinHeap
    bool dijkstra(int src, int dst, int outPath[], int& outLen, int& outCost) const {
        const int INF = 1000000;
        int dist[MAX_STATIONS];
        int parent[MAX_STATIONS];
        bool visited[MAX_STATIONS];

        for (int i = 0; i < numStations; ++i) {
            dist[i] = INF;
            parent[i] = -1;
            visited[i] = false;
        }

        dist[src] = 0;
        MinHeap pq;
        pq.push(0, src);

        while (!pq.isEmpty()) {
            DistNode cur = pq.pop();
            int u = cur.vertex;
            if (visited[u]) continue;
            visited[u] = true;
            if (u == dst) break;

            for (EdgeNode* e = adj[u]; e != nullptr; e = e->next) {
                int v = e->to;
                int nd = dist[u] + e->hazardWeight;
                if (!visited[v] && nd < dist[v]) {
                    dist[v] = nd;
                    parent[v] = u;
                    pq.push(nd, v);
                }
            }
        }

        if (dist[dst] >= INF) {
            outLen = 0;
            outCost = -1;
            return false;
        }

        int rev[MAX_STATIONS];
        int rLen = 0;
        for (int v = dst; v != -1; v = parent[v]) {
            rev[rLen++] = v;
        }
        outLen = rLen;
        for (int i = 0; i < rLen; ++i) {
            outPath[i] = rev[rLen - 1 - i];
        }
        outCost = dist[dst];
        return true;
    }

    // BFS powered by our custom SimpleQueue to find Inspector's minimum hops
    int bfsHops(int src, int dst) const {
        if (src == dst) return 0;
        int hops[MAX_STATIONS];
        for (int i = 0; i < numStations; ++i) hops[i] = -1;

        SimpleQueue<int> q;
        hops[src] = 0;
        q.enqueue(src);

        while (!q.isEmpty()) {
            int u = 0;
            q.dequeue(u);
            for (EdgeNode* e = adj[u]; e != nullptr; e = e->next) {
                if (hops[e->to] == -1) {
                    hops[e->to] = hops[u] + 1;
                    if (e->to == dst) return hops[e->to];
                    q.enqueue(e->to);
                }
            }
        }
        return -1;
    }
};