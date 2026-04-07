#ifndef SJTU_DEQUE_HPP
#define SJTU_DEQUE_HPP

#include "exceptions.hpp"
#include <cstddef>

namespace sjtu {

template <class T> class deque {
private:
    static const int B = 500;
    struct Node {
        alignas(T) unsigned char data[B * sizeof(T)];
        int start;
        int size;
        Node* prev;
        Node* next;

        Node() : start(0), size(0), prev(nullptr), next(nullptr) {}

        T* get(int i) {
            return reinterpret_cast<T*>(data + ((start + i) % B) * sizeof(T));
        }
        const T* get(int i) const {
            return reinterpret_cast<const T*>(data + ((start + i) % B) * sizeof(T));
        }

        void construct(int i, const T& val) {
            new (get(i)) T(val);
        }

        void destruct(int i) {
            get(i)->~T();
        }
    };

    Node* head;
    Node* tail;
    size_t total_size;

    void split(Node* node) {
        Node* new_node = new Node();
        int half = node->size / 2;
        int new_size = node->size - half;
        for (int i = 0; i < new_size; ++i) {
            new_node->construct(i, *node->get(half + i));
            node->destruct(half + i);
        }
        new_node->size = new_size;
        node->size = half;
        
        new_node->next = node->next;
        new_node->prev = node;
        if (node->next) node->next->prev = new_node;
        node->next = new_node;
        if (tail == node) tail = new_node;
    }

    void merge(Node* node) {
        Node* next_node = node->next;
        for (int i = 0; i < next_node->size; ++i) {
            node->construct(node->size + i, *next_node->get(i));
            next_node->destruct(i);
        }
        node->size += next_node->size;
        
        node->next = next_node->next;
        if (next_node->next) next_node->next->prev = node;
        if (tail == next_node) tail = node;
        delete next_node;
    }

    void check_merge(Node* node) {
        if (!node) return;
        while (node->next && node->size + node->next->size <= B / 2) {
            merge(node);
        }
        while (node->prev && node->prev->size + node->size <= B / 2) {
            node = node->prev;
            merge(node);
        }
    }

    void remove_empty(Node* node) {
        if (node->size == 0) {
            if (node->prev) node->prev->next = node->next;
            else head = node->next;
            
            if (node->next) node->next->prev = node->prev;
            else tail = node->prev;
            
            delete node;
        }
    }

    void insert_into_node(Node* node, int i, const T& val) {
        if (i <= node->size / 2) {
            node->start = (node->start - 1 + B) % B;
            if (i > 0) {
                node->construct(0, *node->get(1));
                for (int j = 1; j < i; ++j) {
                    *node->get(j) = *node->get(j + 1);
                }
                *node->get(i) = val;
            } else {
                node->construct(0, val);
            }
            node->size++;
        } else {
            if (i < node->size) {
                node->construct(node->size, *node->get(node->size - 1));
                for (int j = node->size - 1; j > i; --j) {
                    *node->get(j) = *node->get(j - 1);
                }
                *node->get(i) = val;
            } else {
                node->construct(node->size, val);
            }
            node->size++;
        }
    }

    void erase_from_node(Node* node, int i) {
        if (i < node->size / 2) {
            for (int j = i; j > 0; --j) {
                *node->get(j) = *node->get(j - 1);
            }
            node->destruct(0);
            node->start = (node->start + 1) % B;
            node->size--;
        } else {
            for (int j = i; j < node->size - 1; ++j) {
                *node->get(j) = *node->get(j + 1);
            }
            node->destruct(node->size - 1);
            node->size--;
        }
    }

public:
    class const_iterator;
    class iterator {
    public:
        deque* dq;
        Node* node;
        int offset;

        iterator(deque* dq = nullptr, Node* node = nullptr, int offset = 0) : dq(dq), node(node), offset(offset) {}

        iterator operator+(int n) const {
            if (n < 0) return operator-(-n);
            Node* curr = node;
            int off = offset + n;
            if (!curr) {
                if (n == 0) return *this;
                throw invalid_iterator();
            }
            while (curr && off >= curr->size) {
                off -= curr->size;
                curr = curr->next;
            }
            if (!curr) {
                if (off == 0) return iterator(dq, nullptr, 0);
                throw invalid_iterator();
            }
            return iterator(dq, curr, off);
        }

        iterator operator-(int n) const {
            if (n < 0) return operator+(-n);
            Node* curr = node;
            int off = offset - n;
            if (!curr) {
                if (n == 0) return *this;
                curr = dq->tail;
                if (!curr) throw invalid_iterator();
                off += curr->size;
            }
            while (curr && off < 0) {
                curr = curr->prev;
                if (curr) off += curr->size;
            }
            if (!curr) {
                throw invalid_iterator();
            }
            return iterator(dq, curr, off);
        }

        int operator-(const iterator &rhs) const {
            if (dq != rhs.dq) throw invalid_iterator();
            return get_index() - rhs.get_index();
        }

        int get_index() const {
            if (!node) return dq->size();
            int idx = offset;
            Node* curr = node->prev;
            while (curr) {
                idx += curr->size;
                curr = curr->prev;
            }
            return idx;
        }

        iterator& operator+=(int n) {
            *this = *this + n;
            return *this;
        }
        iterator& operator-=(int n) {
            *this = *this - n;
            return *this;
        }

        iterator operator++(int) {
            iterator tmp = *this;
            *this = *this + 1;
            return tmp;
        }
        iterator& operator++() {
            *this = *this + 1;
            return *this;
        }
        iterator operator--(int) {
            iterator tmp = *this;
            *this = *this - 1;
            return tmp;
        }
        iterator& operator--() {
            *this = *this - 1;
            return *this;
        }

        T& operator*() const {
            if (!node) throw invalid_iterator();
            return *node->get(offset);
        }
        T* operator->() const noexcept {
            return node->get(offset);
        }

        bool operator==(const iterator &rhs) const {
            return dq == rhs.dq && node == rhs.node && offset == rhs.offset;
        }
        bool operator==(const const_iterator &rhs) const;
        bool operator!=(const iterator &rhs) const {
            return !(*this == rhs);
        }
        bool operator!=(const const_iterator &rhs) const;
    };

    class const_iterator {
    public:
        const deque* dq;
        const Node* node;
        int offset;

        const_iterator(const deque* dq = nullptr, const Node* node = nullptr, int offset = 0) : dq(dq), node(node), offset(offset) {}
        const_iterator(const iterator& other) : dq(other.dq), node(other.node), offset(other.offset) {}

        const_iterator operator+(int n) const {
            if (n < 0) return operator-(-n);
            const Node* curr = node;
            int off = offset + n;
            if (!curr) {
                if (n == 0) return *this;
                throw invalid_iterator();
            }
            while (curr && off >= curr->size) {
                off -= curr->size;
                curr = curr->next;
            }
            if (!curr) {
                if (off == 0) return const_iterator(dq, nullptr, 0);
                throw invalid_iterator();
            }
            return const_iterator(dq, curr, off);
        }

        const_iterator operator-(int n) const {
            if (n < 0) return operator+(-n);
            const Node* curr = node;
            int off = offset - n;
            if (!curr) {
                if (n == 0) return *this;
                curr = dq->tail;
                if (!curr) throw invalid_iterator();
                off += curr->size;
            }
            while (curr && off < 0) {
                curr = curr->prev;
                if (curr) off += curr->size;
            }
            if (!curr) {
                throw invalid_iterator();
            }
            return const_iterator(dq, curr, off);
        }

        int operator-(const const_iterator &rhs) const {
            if (dq != rhs.dq) throw invalid_iterator();
            return get_index() - rhs.get_index();
        }

        int get_index() const {
            if (!node) return dq->size();
            int idx = offset;
            const Node* curr = node->prev;
            while (curr) {
                idx += curr->size;
                curr = curr->prev;
            }
            return idx;
        }

        const_iterator& operator+=(int n) {
            *this = *this + n;
            return *this;
        }
        const_iterator& operator-=(int n) {
            *this = *this - n;
            return *this;
        }

        const_iterator operator++(int) {
            const_iterator tmp = *this;
            *this = *this + 1;
            return tmp;
        }
        const_iterator& operator++() {
            *this = *this + 1;
            return *this;
        }
        const_iterator operator--(int) {
            const_iterator tmp = *this;
            *this = *this - 1;
            return tmp;
        }
        const_iterator& operator--() {
            *this = *this - 1;
            return *this;
        }

        const T& operator*() const {
            if (!node) throw invalid_iterator();
            return *node->get(offset);
        }
        const T* operator->() const noexcept {
            return node->get(offset);
        }

        bool operator==(const iterator &rhs) const {
            return dq == rhs.dq && node == rhs.node && offset == rhs.offset;
        }
        bool operator==(const const_iterator &rhs) const {
            return dq == rhs.dq && node == rhs.node && offset == rhs.offset;
        }
        bool operator!=(const iterator &rhs) const {
            return !(*this == rhs);
        }
        bool operator!=(const const_iterator &rhs) const {
            return !(*this == rhs);
        }
    };

    deque() : head(nullptr), tail(nullptr), total_size(0) {}
    
    deque(const deque &other) : head(nullptr), tail(nullptr), total_size(0) {
        Node* curr = other.head;
        while (curr) {
            for (int i = 0; i < curr->size; ++i) {
                push_back(*curr->get(i));
            }
            curr = curr->next;
        }
    }

    ~deque() {
        clear();
    }

    deque &operator=(const deque &other) {
        if (this == &other) return *this;
        clear();
        Node* curr = other.head;
        while (curr) {
            for (int i = 0; i < curr->size; ++i) {
                push_back(*curr->get(i));
            }
            curr = curr->next;
        }
        return *this;
    }

    T &at(const size_t &pos) {
        if (pos >= total_size) throw index_out_of_bound();
        Node* curr = head;
        size_t p = pos;
        while (curr && p >= curr->size) {
            p -= curr->size;
            curr = curr->next;
        }
        return *curr->get(p);
    }
    
    const T &at(const size_t &pos) const {
        if (pos >= total_size) throw index_out_of_bound();
        const Node* curr = head;
        size_t p = pos;
        while (curr && p >= curr->size) {
            p -= curr->size;
            curr = curr->next;
        }
        return *curr->get(p);
    }
    
    T &operator[](const size_t &pos) {
        return at(pos);
    }
    
    const T &operator[](const size_t &pos) const {
        return at(pos);
    }

    const T &front() const {
        if (!head) throw container_is_empty();
        return *head->get(0);
    }
    
    const T &back() const {
        if (!tail) throw container_is_empty();
        return *tail->get(tail->size - 1);
    }

    iterator begin() {
        return iterator(this, head, 0);
    }
    
    const_iterator cbegin() const {
        return const_iterator(this, head, 0);
    }

    iterator end() {
        return iterator(this, nullptr, 0);
    }
    
    const_iterator cend() const {
        return const_iterator(this, nullptr, 0);
    }

    bool empty() const {
        return total_size == 0;
    }

    size_t size() const {
        return total_size;
    }

    void clear() {
        Node* curr = head;
        while (curr) {
            for (int i = 0; i < curr->size; ++i) {
                curr->destruct(i);
            }
            Node* next = curr->next;
            delete curr;
            curr = next;
        }
        head = tail = nullptr;
        total_size = 0;
    }

    iterator insert(iterator pos, const T &value) {
        if (pos.dq != this) throw invalid_iterator();
        if (!pos.node) {
            push_back(value);
            return iterator(this, tail, tail->size - 1);
        }
        Node* curr = pos.node;
        int off = pos.offset;
        
        if (curr->size == B) {
            split(curr);
            if (off > curr->size) {
                off -= curr->size;
                curr = curr->next;
            }
        }
        
        insert_into_node(curr, off, value);
        total_size++;
        return iterator(this, curr, off);
    }

    iterator erase(iterator pos) {
        if (pos.dq != this || !pos.node) throw invalid_iterator();
        int idx = pos.get_index();
        Node* curr = pos.node;
        int off = pos.offset;
        
        erase_from_node(curr, off);
        total_size--;
        
        if (curr->size == 0) {
            remove_empty(curr);
        } else {
            check_merge(curr);
        }
        
        return begin() + idx;
    }

    void push_back(const T &value) {
        if (!tail) {
            head = tail = new Node();
        }
        if (tail->size == B) {
            split(tail);
        }
        tail->construct(tail->size, value);
        tail->size++;
        total_size++;
    }

    void pop_back() {
        if (!tail) throw container_is_empty();
        tail->destruct(tail->size - 1);
        tail->size--;
        total_size--;
        if (tail->size == 0) {
            remove_empty(tail);
        } else {
            check_merge(tail);
        }
    }

    void push_front(const T &value) {
        if (!head) {
            head = tail = new Node();
        }
        if (head->size == B) {
            split(head);
        }
        head->start = (head->start - 1 + B) % B;
        head->construct(0, value);
        head->size++;
        total_size++;
    }

    void pop_front() {
        if (!head) throw container_is_empty();
        head->destruct(0);
        head->start = (head->start + 1) % B;
        head->size--;
        total_size--;
        if (head->size == 0) {
            remove_empty(head);
        } else {
            check_merge(head);
        }
    }
};

template <class T>
inline bool deque<T>::iterator::operator==(const const_iterator &rhs) const {
    return dq == rhs.dq && node == rhs.node && offset == rhs.offset;
}

template <class T>
inline bool deque<T>::iterator::operator!=(const const_iterator &rhs) const {
    return !(*this == rhs);
}

} // namespace sjtu

#endif