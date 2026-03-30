#include <iostream>
#include <cstdio>
#include <random>

std::mt19937 rng(std::random_device{}());

template<class Key>
class ESet {
public:
    struct Node {
        Key key;
        int lev;
        Node *lson;
        Node *rson;
        size_t sz;
        int cnt;

        Node(const Key &k): key(k), lev(rng()), lson(nullptr), rson(nullptr), sz(1), cnt(1) {}
        Node(const Key &k, int l, Node *lson = nullptr, Node *rson = nullptr)
            : key(k), lev(l), lson(lson), rson(rson), sz(1), cnt(1) {
            if (lson) { sz += lson->sz; ++lson->cnt; }
            if (rson) { sz += rson->sz; ++rson->cnt; }
        }
    };

    Node *root;
    size_t s;
    Key min_key;
    Key max_key;

    static const int MAX_POOL = 100000;
    static Node *pool[MAX_POOL];
    static int pool_top;

    ESet() : root(nullptr), s(0) {}

    ~ESet() { if (root) clear(root); }

    ESet(const ESet &other) : root(other.root), s(other.s), min_key(other.min_key), max_key(other.max_key) {
        if (root) ++root->cnt;
    }

    ESet &operator=(const ESet &other) {
        if (this != &other) {
            if (root)
                clear(root);
            root = other.root;
            s = other.s;
            min_key = other.min_key;
            max_key = other.max_key;
            if (root) ++root->cnt;
        }
        return *this;
    }

    ESet(ESet &&other) noexcept : root(other.root), s(other.s), min_key(other.min_key), max_key(other.max_key) {
        other.root = nullptr;
        other.s = 0;
    }

    ESet &operator=(ESet &&other) noexcept {
        if (this != &other) {
            if (root)
                clear(root);
            root = other.root;
            s = other.s;
            min_key = other.min_key;
            max_key = other.max_key;
            other.root = nullptr;
            other.s = 0;
        }
        return *this;
    }

    static Node* alloc(const Key &k) {
        Node *node;
        if (pool_top) {
            node = pool[--pool_top];
            node->key = k;
            node->lson = node->rson = nullptr;
            node->sz = 1;
            node->cnt = 1;
        } else {
            node = new Node(k);
        }
        return node;
    }

    static Node* alloc(const Key &k, int lev, Node *l, Node *r) {
        Node *node;
        if (pool_top) {
            node = pool[--pool_top];
            node->key = k;
            node->lev = lev;
            node->lson = l;
            node->rson = r;
            node->sz = 1;
            node->cnt = 1;
            if (l) node->sz += l->sz, ++l->cnt;
            if (r) node->sz += r->sz, ++r->cnt;
        } else {
            node = new Node(k, lev, l, r);
        }
        return node;
    }

    static void clear(Node *node) {
        if (--node->cnt == 0) {
            if (node->lson) clear(node->lson);
            if (node->rson) clear(node->rson);
            if (pool_top < MAX_POOL)
                pool[pool_top++] = node;
            else
                delete node;
        }
    }

    void update(Node *node) const {
        if (node) {
            node->sz = 1;
            if (node->lson) node->sz += node->lson->sz;
            if (node->rson) node->sz += node->rson->sz;
        }
    }

    Node* merge(Node *left, Node *right) const {
        if (!left) return right;
        if (!right) return left;

        if (left->lev > right->lev) {
            left->rson = merge(left->rson, right);
            update(left);
            return left;
        } else {
            right->lson = merge(left, right->lson);
            update(right);
            return right;
        }
    }

    void split(Node *node, const Key &key, Node *&left, Node *&right) const {
        if (!node) {
            left = right = nullptr;
            return;
        }

        if (node->key <= key) {
            if (!node->cnt) {
                left=node;
                ++node->cnt;
                if (node->rson) {
                    --node->rson->cnt;
                }
            }
            else
                left = alloc(node->key, node->lev, node->lson, nullptr);
            split(node->rson, key, left->rson, right);
            update(left);
        } else {
            if (!node->cnt) {
                right=node;
                ++node->cnt;
                if (node->lson) {
                    --node->lson->cnt;
                }
            }
            else
                right = alloc(node->key, node->lev, nullptr, node->rson);
            split(node->lson, key, left, right->lson);
            update(right);
        }
    }

    void splitNotEqual(Node *node, const Key &key, Node *&left, Node *&right) const {
        if (!node) {
            left = right = nullptr;
            return;
        }

        if (node->key < key) {
            if (!node->cnt) {
                left=node;
                ++node->cnt;
                if (node->rson) {
                    --node->rson->cnt;
                }
            }
            else
                left = alloc(node->key, node->lev, node->lson, nullptr);
            splitNotEqual(node->rson, key, left->rson, right);
            update(left);
        } else {
            if (!node->cnt) {
                right=node;
                ++node->cnt;
                if (node->lson) {
                    --node->lson->cnt;
                }
            }
            else
                right = alloc(node->key, node->lev, nullptr, node->rson);
            splitNotEqual(node->lson, key, left, right->lson);
            update(right);
        }
    }

    template<class... Args>
    bool emplace(Args &&... args) {
        Key key(std::forward<Args>(args)...);
        if (!s) {
            root = alloc(key);
            min_key = max_key = key;
            s = 1;
            return true;
        }

        if (find(key)) return false;

        if (key < min_key) min_key = key;
        if (key > max_key) max_key = key;

        Node *left, *right;
        Node *new_node = alloc(key);
        --root->cnt;
        split(root, key, left, right);
        root = merge(left, merge(new_node, right));
        ++s;
        return true;
    }

    bool erase(const Key &key) {
        if (!find(key)) return false;

        Node *left, *left1, *right, *mid;
        --root->cnt;
        split(root, key, left, right);
        if (left) --left->cnt;
        splitNotEqual(left, key, left1, mid);
        root = merge(left1, right);
        --s;
        clear(mid);

        if (key == min_key && root) {
            Node *cur = root;
            while (cur->lson) cur = cur->lson;
            min_key = cur->key;
        }
        if (key == max_key && root) {
            Node *cur = root;
            while (cur->rson) cur = cur->rson;
            max_key = cur->key;
        }

        return true;
    }

    bool find(const Key &key) const {
        Node *cur = root;
        while (cur) {
            if (cur->key == key) return true;
            cur = (key < cur->key) ? cur->lson : cur->rson;
        }
        return false;
    }

    size_t range(const Key &l, const Key &r) {
        if (l > r || !s) return 0;
        Node *left, *left1, *right, *mid;
        --root->cnt;
        split(root, r, left, right);
        if (left) --left->cnt;
        splitNotEqual(left, l, left1, mid);
        size_t ans = mid ? mid->sz : 0;
        root = merge(merge(left1, mid), right);
        return ans;
    }

    Key nextKey(const Key &key) {
        Node *cur = root;
        Key ans = key;
        bool found = false;
        while (cur) {
            if (cur->key > key) {
                ans = cur->key;
                found = true;
                cur = cur->lson;
            } else {
                cur = cur->rson;
            }
        }
        return found ? ans : -1;
    }

    Key preKey(const Key &key) {
        Node *cur = root;
        Key ans = key;
        bool found = false;
        while (cur) {
            if (cur->key < key) {
                ans = cur->key;
                found = true;
                cur = cur->rson;
            } else {
                cur = cur->lson;
            }
        }
        return found ? ans : -1;
    }
};

template<class Key>
typename ESet<Key>::Node *ESet<Key>::pool[MAX_POOL];

template<class Key>
int ESet<Key>::pool_top = 0;

inline long long read() {
    long long x = 0; int f = 1; char ch = getchar();
    while (ch < '0' || ch > '9') { if (ch == '-') f = -1; ch = getchar(); }
    while (ch >= '0' && ch <= '9') { x = (x << 3) + (x << 1) + (ch & 15); ch = getchar(); }
    return x * f;
}

inline void write(long long x) {
    if (x < 0) { putchar('-'); x = -x; }
    static char buf[20]; int top = 0;
    do { buf[top++] = (x % 10) + '0'; x /= 10; } while (x);
    while (top--) putchar(buf[top]);
}

int main() {
    ESet<long long> s[30000];
    long long it = 0;
    char op;
    int lst = 0, it_a = -1, valid = 0;
    while ((op = getchar()) != EOF) {
        long long a, b, c;
        switch (op) {
            case '0':
                a = read(); b = read();
                if (s[a].emplace(b)) { it_a = a; it = b; valid = 1; }
                break;
            case '1':
                a = read(); b = read();
                if (valid && it_a == a && it == b) valid = 0;
                s[a].erase(b);
                break;
            case '2':
                a = read(); s[++lst] = s[a]; break;
            case '3':
                a = read(); b = read();
                if (s[a].find(b)) { printf("true\n"); it_a = a; it = b; valid = 1; }
                else printf("false\n");
                break;
            case '4':
                a = read(); b = read(); c = read();
                write(s[a].range(b, c)); putchar('\n');
                break;
            case '5':
                if (valid) {
                    if (s[it_a].s == 0 || s[it_a].min_key == it) valid = 0;
                    else it = s[it_a].preKey(it), write(it), putchar('\n');
                }
                if (!valid) write(-1), putchar('\n');
                break;
            case '6':
                if (valid) {
                    if (s[it_a].s == 0 || s[it_a].max_key == it) valid = 0;
                    else it = s[it_a].nextKey(it), write(it), putchar('\n');
                }
                if (!valid) write(-1), putchar('\n');
                break;
        }
    }
    return 0;
}