 
#include "parameter.h"

#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <time.h>
#include <cassert>
#include <queue>

using namespace std;

namespace bufmanager {

  typedef struct timeval Timeval;

  typedef struct QNode {
    struct QNode *prev, *next;
    unsigned pageId; // the page number stored in this QNode
    char *page;
    bool dirty;
    bool visit;
    int useTime;
  } QNode;

  // A Queue (A FIFO collection of Queue Nodes)
  typedef struct Queue {
    unsigned count;          // Number of filled frames
    unsigned size; // total number of frames
    QNode *front, *rear;
  } Queue;

  // A hash (Collection of pointers to Queue Nodes)
  typedef struct Hash {
    int capacity;  // how many pages can be there
    QNode **array; // an array of queue nodes
  } Hash;

  typedef struct GHash {
    int capacity;  // how many pages can be there
    int *array; // an array of queue nodes
  } GHash;

  class Buffer {
    // This class maintains specific property of the buffer.
    // You definitely need to modify this part
    // You need to add more variables here for your implementation. For example, currently the bufferpool itself is missing

    private:
    Buffer(Simulation_Environment* _env);
    static Buffer* buffer_instance;

    public:
    static long max_buffer_size;  //in pages
    static int g_size;
    
    static Buffer* getBufferInstance(Simulation_Environment* _env);
    static Buffer* newBufferInstance(Simulation_Environment* _env);

    static Queue* queue;
    static Hash* hash;
    static std::deque<int>* g_queue;
    static GHash* g_hash;
    static QNode* hand;
    static int stay_time;
    static int reset_num;
    static int hand_position;
    static vector<QNode*>* QNodeBuffer;

    static int buffer_hit;
    static int buffer_miss;
    static int read_io;
    static int write_io;

    static int op_time;

    static float read_lat;
    static float write_lat;

    static Timeval start_time;
    static Timeval complete_time;
    bool check_g(int now);

    int SIEVE();
    int LRU();
    int CFLRU();
    int LRUWSR();
    int CLOCK();
    int SIEVE_stay();
    int SIEVE_pos();
    int SIEVE_g();
    int SIEVE_k();

    static int printBuffer();
    static int printStats();
    static int get_hit();
    static int hand_pos();
    static long time_diff(Timeval end, Timeval start);
  };

  class Disk {
    private: 
    public:
  };


  class WorkloadExecutor {
    private:
    public:
    static int read(Buffer* buffer_instance, int pageId, int offset, int algorithm);
    static int write(Buffer* buffer_instance, int pageId, int offset, const string new_entry, int algorithm);
    static int search(Buffer* buffer_instance, int pageId);
    static int unpin(Buffer* buffer_instance, int pageId);
    static int flush_all(Buffer* buffer_instance, int algorithm);

  };
}
