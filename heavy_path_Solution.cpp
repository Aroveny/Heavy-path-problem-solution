#pragma GCC optimize("O2")
#include <bits/stdc++.h>
using namespace std;

const double TIME_LIMIT = 28.0;  
auto start_time = chrono::steady_clock::now();
double elapsed() { return chrono::duration<double>(chrono::steady_clock::now() - start_time).count(); }

struct Edge { int to, w; };
int N, M;
vector<vector<Edge>> adj;        
vector<int> path;                
vector<int> pos;                  
long long score;                  
double temp, average_weight;      
mt19937 rng(1);

vector<int> mark, parent;         
vector<long long> dist;
int stamp = 0;

int weight(int u, int v) {       
    if (adj[u].size() > adj[v].size()) swap(u, v);
    for (Edge& e : adj[u]) if (e.to == v) return e.w;
    return 0;
}

bool accept(long long delta) {    
    return delta >= 0 || rng() / 4294967296.0 < exp(delta / temp);
}

void add(int v) { pos[v] = path.size(); path.push_back(v); }
void remove_last() { pos[path.back()] = -1; path.pop_back(); }

void reverse_from(int i) {        
    reverse(path.begin() + i, path.end());
    for (int k = i; k < (int)path.size(); k++) pos[path[k]] = k;
}


void end_move() {
    int e = path.back(), L = path.size();
    Edge ed = adj[e][rng() % adj[e].size()];
    int v = ed.to;
    if (pos[v] < 0) {                         
        if (accept(ed.w)) { add(v); score += ed.w; }
    } else if (pos[v] == L - 2) {             
        if (L > 2 && accept(-ed.w)) { remove_last(); score -= ed.w; }
    } else {                                 
        long long delta = ed.w - weight(v, path[pos[v] + 1]);
        if (accept(delta)) { reverse_from(pos[v] + 1); score += delta; }
    }
}


void regrow_move() {
    if (path.size() <= 2) return;
    int chop = 1 + rng() % min((int)path.size() - 2, 16);
    long long delta = 0;
    vector<int> chopped;
    for (int i = 0; i < chop; i++) {
        delta -= weight(path.back(), path[path.size() - 2]);
        chopped.push_back(path.back());
        remove_last();
    }
    int grown = 0;
    vector<Edge> options;
    while (true) {
        options.clear();
        for (Edge& ed : adj[path.back()]) if (pos[ed.to] < 0) options.push_back(ed);
        if (options.empty()) break;
        Edge pick = options[rng() % options.size()];
        add(pick.to);
        delta += pick.w;
        grown++;
    }
    if (accept(delta)) { score += delta; return; }
    for (int i = 0; i < grown; i++) remove_last();
    for (int i = chop - 1; i >= 0; i--) add(chopped[i]);
}


void detour_move() {
    int L = path.size();
    if (L < 3) return;
    int i = rng() % (L - 1), p = path[i];
    stamp++;
    mark[p] = stamp;                          
    dist[p] = 0;
    for (int k = i + 1; k < L && k <= i + 24; k++) {
        mark[path[k]] = stamp;
        dist[path[k]] = dist[path[k - 1]] + weight(path[k - 1], path[k]);
    }
    long long best = LLONG_MIN;               
    int best_u = -1, best_q = -1;
    int offset = rng() % 1024;               
    vector<pair<int, int>> st = {{p, 0}};     
    for (int looked = 0; looked < 64 && !st.empty(); looked++) {
        int u = st.back().first, d = adj[u].size();
        if (st.back().second == d) { st.pop_back(); continue; }
        Edge e = adj[u][(offset + st.back().second++) % d];
        int v = e.to;
        if (pos[v] >= 0) {                    
            if (u != p && v != p && mark[v] == stamp && dist[u] + e.w - dist[v] > best) {
                best = dist[u] + e.w - dist[v];
                best_u = u;
                best_q = v;
            }
        } else if (mark[v] != stamp) {       
            mark[v] = stamp;
            dist[v] = dist[u] + e.w;
            parent[v] = u;
            st.push_back({v, 0});
        }
    }
    if (best_u < 0 || !accept(best)) return;
    vector<int> detour;                       
    for (int v = best_u; v != p; v = parent[v]) detour.push_back(v);
    reverse(detour.begin(), detour.end());
    vector<int> tail(path.begin() + pos[best_q], path.end());
    while ((int)path.size() > i + 1) remove_last();
    for (int v : detour) add(v);
    for (int v : tail) add(v);
    score += best;
}

struct Piece { vector<int> path; long long score, bound; };  


void anneal(Piece& piece, double deadline) {
    while (!path.empty()) remove_last();          
    for (int v : piece.path) add(v);
    score = piece.score;
    double begin = elapsed();
    long long last_save = 0;
    for (long long it = 0; ; it++) {
        if (it % 1024 == 0) {                    
            double now = elapsed();
            if (now >= deadline) break;
            temp = average_weight * pow(0.01, (now - begin) / (deadline - begin));   
        }
        if (it % 4096 == 0) reverse_from(0);     
        int dice = rng() % 32;
        if (dice < 4) regrow_move();              
        else if (dice < 6) detour_move();         
        else end_move();                          
        
        if (score > piece.score && it - last_save >= (long long)path.size()) {
            piece.score = score;
            piece.path = path;
            last_save = it;
        }
    }
    if (score > piece.score) { piece.score = score; piece.path = path; }
}


vector<int> farthest(int start, vector<int>& reached) {
    stamp++;
    mark[start] = stamp;
    dist[start] = 0;
    parent[start] = -1;
    reached.assign(1, start);
    int far = start;
    vector<pair<int, int>> st = {{start, 0}};   
    while (!st.empty()) {
        int u = st.back().first;
        if (st.back().second == (int)adj[u].size()) { st.pop_back(); continue; }
        Edge e = adj[u][st.back().second++];
        if (mark[e.to] == stamp) continue;
        mark[e.to] = stamp;
        dist[e.to] = dist[u] + e.w;
        parent[e.to] = u;
        reached.push_back(e.to);
        if (dist[e.to] > dist[far]) far = e.to;
        st.push_back({e.to, 0});
    }
    vector<int> p;
    for (int v = far; v != -1; v = parent[v]) p.push_back(v);
    return p;
}

int main() {
    if (scanf("%d %d", &N, &M) != 2) return 0;
    adj.assign(N, {});
    double weight_sum = 0;
    int edges = 0;
    for (int i = 0; i < M; i++) {
        int u, v, w;
        if (scanf("%d %d %d", &u, &v, &w) != 3) break;
        if (u == v || u < 0 || v < 0 || u >= N || v >= N) continue;   
        adj[u].push_back({v, w});
        adj[v].push_back({u, w});
        weight_sum += w;
        edges++;
    }
    if (edges == 0) { printf("1\n0\n"); return 0; }
    for (auto& list : adj) sort(list.begin(), list.end(), [](const Edge& a, const Edge& b) { return a.w > b.w; });
    pos.assign(N, -1);
    mark.assign(N, 0);
    parent.assign(N, -1);
    dist.assign(N, 0);

    average_weight = weight_sum / edges;

    vector<Piece> pieces;
    vector<char> done(N, 0);
    vector<int> reached;
    for (int root = 0; root < N; root++) {
        if (done[root] || adj[root].empty()) continue;
        Piece p;
        int a = farthest(root, reached)[0];      
        p.bound = 0;
        for (int v : reached) { done[v] = 1; p.bound += adj[v][0].w; }
        p.path = farthest(a, reached);           
        p.score = dist[p.path[0]];
        pieces.push_back(p);
    }
    sort(pieces.begin(), pieces.end(), [](const Piece& x, const Piece& y) { return x.score > y.score; });

    
    long long start_best = pieces[0].score;
    double bound_left = 0;
    for (Piece& p : pieces) if (p.bound > start_best) bound_left += p.bound;
    int best = 0;
    for (int i = 0; i < (int)pieces.size(); i++) {
        Piece& p = pieces[i];
        if (p.bound <= start_best) continue;           
        double share = p.bound / bound_left;
        bound_left -= p.bound;
        if (p.bound <= pieces[best].score) continue;    
        double now = elapsed();
        anneal(p, now + (TIME_LIMIT - now) * share);
        if (p.score > pieces[best].score) best = i;
    }

    vector<int>& answer = pieces[best].path;
    printf("%d\n", (int)answer.size());
    for (size_t i = 0; i < answer.size(); i++) printf("%d%c", answer[i], i + 1 == answer.size() ? '\n' : ' ');
}
