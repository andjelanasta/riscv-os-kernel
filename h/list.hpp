// preuzeto sa 7. vezbi
#ifndef _list
#define _list

template<typename T>
class List {
private:
    struct Elem {
        T* data;
        Elem* next;
        Elem(T* data, Elem* next) : data(data), next(next) {}
    };
    Elem *head, *tail, *iter;

public:
    List() : head(0), tail(0), iter(0) {}

    List(const List<T>&) = delete;

    List<T>& operator=(const List<T>&) = delete;

    void toBeginning() {
        iter = head;
    }

    void nextElem() {
        iter = iter->next;
    }

    void insertAfterIter(T* data) {
        Elem* elem = new Elem(data, iter->next);
        iter->next = elem;
    }

    T* peekNext() {
        if (iter->next) return iter->next->data;
        else return nullptr;
    };

    void removeNext() {
        if (!iter->next) return;
        Elem* toRemove = iter->next;
        iter->next = iter->next->next;
        delete toRemove;
    }

    void addFirst(T* data) {
        Elem* elem = new Elem(data, head);
        head = elem;
        if (!tail) { tail = head; }
    }

    void addLast(T* data) {
        Elem* elem = new Elem(data, 0);
        if (tail) {
            tail->next = elem;
            tail = elem;
        }
        else {
            head = tail = elem;
        }
    }

    T* removeFirst() {
        if (!head) { return nullptr; }
        Elem *elem = head;
        head = head->next;
        if (!head) { tail = 0; }

        T* ret = elem->data;
        delete elem;
        return ret;
    }

    T* peekFirst() {
        if (!head) { return nullptr; }
        return head->data;
    }

    T* removeLast() {
        if (!head) { return nullptr; }
        Elem* prev = 0;
        for (Elem* curr = head; curr && curr != tail; curr = curr->next) {
            prev = curr;
        }

        Elem* elem = tail;
        if (prev) { prev->next = 0; }
        else { head = 0; }
        tail = prev;

        T* ret = elem->data;
        delete elem;
        return ret;
    }

    T* peekLast() {
        if (!tail) { return 0; }
        return tail->data;
    }
};

#endif 