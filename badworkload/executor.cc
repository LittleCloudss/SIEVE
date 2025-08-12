#include <iostream>
#include <cmath>
#include <sys/time.h>
#include <vector>
#include <cstdlib>
#include <algorithm>
#include <iomanip>
#include <fstream>

#include "parameter.h"
#include "executor.h"

using namespace std;
using namespace bufmanager;

Buffer *Buffer::buffer_instance;
long Buffer::max_buffer_size = 0;
int Buffer::g_size;
int Buffer::buffer_hit = 0;
int Buffer::buffer_miss = 0;
int Buffer::read_io = 0;
int Buffer::write_io = 0;
int Buffer::stay_time = 0;
int Buffer::reset_num = 0;
int Buffer::hand_position = 0;

int Buffer::op_time = 0;

float Buffer::read_lat = 0;
float Buffer::write_lat = 0;

Timeval Buffer::start_time;
Timeval Buffer::complete_time;

Queue* Buffer::queue;
Hash* Buffer::hash;
std::deque<int>* Buffer::g_queue;
GHash* Buffer::g_hash;
QNode* Buffer::hand;
vector<QNode*>* Buffer::QNodeBuffer;

QNode* newQNode();
Queue* createQueue(int size);
Hash* createHash(int capacity);

Buffer::Buffer(Simulation_Environment *_env)
{
  hand = NULL;
  buffer_hit = 0;
  buffer_miss = 0;
  read_io = 0;
  write_io = 0;
  read_lat = 0;
  write_lat = 0;
  reset_num = 0;
  max_buffer_size = _env->buffer_size_in_pages;
  

  queue = createQueue(_env->buffer_size_in_pages);
  hash = createHash(_env->disk_size_in_pages);
  if(_env->algorithm == 9)
  {
    g_size = _env->buffer_size_in_pages / _env->special_num;
    g_queue = new std::deque<int>();
    g_hash = (GHash *)malloc(sizeof(GHash));
    // Create an array of pointers for refering queue nodes
    g_hash->array = (int *)malloc(_env->disk_size_in_pages * sizeof(int));
    for (int i = 0; i < g_size; ++i)
      g_hash->array[i] = 0; 
    // g_hash = createHash(_env->disk_size_in_pages);
  }
  QNodeBuffer = new std::vector<QNode*>();
  for(int i = 0; i < _env->buffer_size_in_pages; i++) {
    QNode *temp = newQNode();
    QNodeBuffer->push_back(temp);
  }
}

Buffer *Buffer::getBufferInstance(Simulation_Environment *_env)
{
  if (buffer_instance == 0)
    buffer_instance = new Buffer(_env);
  return buffer_instance;
}

Buffer *Buffer::newBufferInstance(Simulation_Environment *_env)
{
  buffer_instance = new Buffer(_env);
  return buffer_instance;
}


QNode* newQNode() 
{
  // Allocate memory
  QNode *temp = (QNode *)malloc(sizeof(QNode));
  temp->pageId = 0;
  temp->page = (char *)malloc(PAGE_SIZE);
  temp->prev = temp->next = NULL;   // Initialize prev and next as NULL
  temp->dirty = false;
  temp->useTime = 0;
  return temp;
}

QNode* QNodeFromBuffer(vector<QNode*> *QNodeBuffer) 
{
  QNode *temp = QNodeBuffer->back();
  QNodeBuffer->pop_back();
  temp->pageId = 0;
  temp->prev = temp->next = NULL;
  temp->dirty = false;
  temp->visit = false;
  temp->useTime = 0;
  memset(temp->page, 0, PAGE_SIZE);
  return temp;
}

// The queue can have at most 'size' nodes 
Queue* createQueue(int size) 
{
  Queue *queue = (Queue *)malloc(sizeof(Queue));
  queue->count = 0;
  queue->front = queue->rear = NULL;
  queue->size = size;
  return queue;
} 

// A utility function to create an empty Hash of given capacity 
Hash* createHash(int capacity) 
{
  Hash *hash = (Hash *)malloc(sizeof(Hash));
  hash->capacity = capacity;
  // Create an array of pointers for refering queue nodes
  hash->array = (QNode **)malloc(hash->capacity * sizeof(QNode *));
  for (int i = 0; i < hash->capacity; ++i)
    hash->array[i] = NULL;  // Initialize all hash entries as empty
  return hash;
}

// A function to check if there is slot available in memory
int AreAllFramesFull(Queue *queue)
{
  return queue->count == queue->size;
}

// A utility function to check if queue is empty
int isQueueEmpty(Queue *queue)
{
  return queue->rear == NULL;
}

void enQueue(Queue *queue, QNode *node)
{
  queue->count++;
  if (isQueueEmpty(queue)) {
    queue->front = queue->rear = node;
    return;
  }
  node->next = queue->front;
  queue->front->prev = node;
  queue->front = node;
}

void deQueue(Queue *queue, QNode *node)
{
  queue->count--;
  if(queue->front == queue->rear) {
    queue->front = queue->rear = NULL;
    return;
  }
  
  if(queue->front == node) {
    queue->front = node->next;
    node->next->prev = NULL;
  }
  else if(queue->rear == node) {
    queue->rear = node->prev;
    node->prev->next = NULL;
  }
  else {
    node->prev->next = node->next;
    node->next->prev = node->prev;
  }
}

// The below 'getContentByPageId' function gets the content of the passed in 'pageId' from disk (rawdata_database.dat)
string getContentByPageId(int pageId)
{
  long offset = static_cast<long>(pageId) * PAGE_SIZE; // Calculating offset

  ifstream file("rawdata_database.dat", ios::binary);

  if (file.is_open())
  {
    char buffer[PAGE_SIZE];
    gettimeofday(&(Buffer::start_time), NULL);
    file.seekg(offset, ios::beg); // Seek to the corresponding position in the file

    file.read(buffer, PAGE_SIZE); // Read the page content of size 'PAGE_SIZE' into the buffer
    gettimeofday(&(Buffer::complete_time), NULL);
    Buffer::read_lat += Buffer::time_diff(Buffer::complete_time, Buffer::start_time);

    file.close();

    return string(buffer, PAGE_SIZE); // Convert the buffer into a string and return
  }
  else
  {
    cerr << "Unable to open the rawdata_database.dat file" << endl;
  }

  // If the pageId is not found or the file cannot be opened, return an empty string
  return "";
}

void write_back_to_disk(int pageId, const char *content)
{
    // long offset = static_cast<long>(pageId) * PAGE_SIZE;

    // fstream file("rawdata_database.dat", fstream ::binary | fstream::out | fstream::in);

    // if (file.is_open())
    // {
    //     gettimeofday(&(Buffer::start_time), NULL);
    //     file.seekp(offset); // Seek to the corresponding position in the file

    //     file.write(content, PAGE_SIZE); // Write the page content to the disk
    //     gettimeofday(&(Buffer::complete_time), NULL);
    //     Buffer::write_lat += Buffer::time_diff(Buffer::complete_time, Buffer::start_time);
        
    //     file.close();
    // }
    // else
    // {
    //     cerr << "Unable to open the rawdata_database.dat file" << endl;
    // }
}

int WorkloadExecutor::search(Buffer* buffer_instance, int pageId)
{
  QNode *reqPage = buffer_instance->hash->array[pageId];
  if (reqPage == NULL) {
    return -1;
  }
  else {
    return 1;
  }
}

bool Buffer::check_g(int now)
{
  
  return g_hash->array[now] > 0;
}

QNode* ReferencePage(Queue *queue, Hash *hash, vector<QNode*> *QNodeBuffer, unsigned pageId, bool isWrite, int algorithm)
{
  if(algorithm == 7) {
      Buffer::reset_num ++;
      if(Buffer::reset_num == Simulation_Environment::getInstance()->special_num * Simulation_Environment::getInstance()->buffer_size_in_pages)
      {
        Buffer::reset_num = 0;
        Buffer::hand = NULL;
      }
  }
  if(algorithm == 8) {
      if(Buffer::hand_position <  Simulation_Environment::getInstance()->buffer_size_in_pages / Simulation_Environment::getInstance()->special_num)
      {
        Buffer::hand = NULL;
      }
  }
  QNode *reqPage = hash->array[pageId];
  // Buffer::op_time ++;
  // if(Buffer::op_time == 10000) {
  //   Buffer::op_time = 0;
  //   Buffer::hand = Buffer::queue->rear;
  // }
  if (reqPage == NULL) {
    Buffer::buffer_miss++;
    Buffer::read_io++;
    string content;
    // content = getContentByPageId(pageId);
    if(AreAllFramesFull(queue)) {
      Simulation_Environment *_env = Simulation_Environment::getInstance();
      Buffer* buffer_instance = Buffer::getBufferInstance(_env);
      if(algorithm == 1) {
        buffer_instance->SIEVE();
      }
      else if(algorithm == 2) {
        buffer_instance->LRU();
      }
      else if(algorithm == 3) {
        buffer_instance->CFLRU();
      }
      else if(algorithm == 4) {
        buffer_instance->LRUWSR();
      }
      else if(algorithm == 5) {
        buffer_instance->CLOCK();
        reqPage = buffer_instance->hand;
        reqPage->pageId = pageId;
        reqPage->dirty = false;
        reqPage->visit = false;
        reqPage->useTime = 0;
        memcpy(reqPage->page, content.c_str(), PAGE_SIZE);
        hash->array[pageId] = reqPage;
        buffer_instance->hand = buffer_instance->hand->next;
        if(buffer_instance->hand == NULL) {
          buffer_instance->hand = queue->front;
        }
        return reqPage;
      }
      else if(algorithm == 6) {
        buffer_instance->SIEVE_stay();
      }
      else if(algorithm == 7) {
        buffer_instance->SIEVE();
      }
      else if(algorithm == 8) {
        buffer_instance->SIEVE_pos();
      }
      else if(algorithm == 9) {
        buffer_instance->SIEVE_g();
      }
      else if(algorithm == 10) {
        buffer_instance->SIEVE_k();
      }
    }
    reqPage = QNodeFromBuffer(QNodeBuffer);
    reqPage->pageId = pageId;
    enQueue(queue, reqPage);
    memcpy(reqPage->page, content.c_str(), PAGE_SIZE);
    hash->array[pageId] = reqPage;

    //SIEVE stay
    if(Buffer::stay_time == Simulation_Environment::getInstance()->special_num && algorithm == 6) {
      reqPage->visit = true;
    }
    //SIEVE ghost
    if(algorithm == 9 && Buffer::getBufferInstance(Simulation_Environment::getInstance())->check_g(pageId))
    {
      reqPage->visit = true;
    }
  }
  else {
    Buffer::buffer_hit++;
    if(algorithm == 1 || algorithm == 6 || algorithm == 7 || algorithm == 8 || algorithm == 9) {
      reqPage->visit = true;
    }
    else if(algorithm == 2) {
      deQueue(queue, reqPage);
      enQueue(queue, reqPage);
    }
    else if(algorithm == 3) {
      deQueue(queue, reqPage);
      enQueue(queue, reqPage);
    }
    else if(algorithm == 4) {
      reqPage->visit = false;
      deQueue(queue, reqPage);
      enQueue(queue, reqPage);
    }
    else if(algorithm == 5 || algorithm == 10) {
      reqPage->useTime ++;
    }
  }

  return reqPage;
}

int WorkloadExecutor::read(Buffer* buffer_instance, int pageId, int offset, int algorithm)
{
  bool isWrite = false;
  ReferencePage(buffer_instance->queue, buffer_instance->hash, buffer_instance->QNodeBuffer, pageId, isWrite, algorithm);
  return 1;
}


int WorkloadExecutor::write(Buffer* buffer_instance, int pageId, int offset, const string new_entry, int algorithm)
{
  bool isWrite = true;
  QNode *temp = ReferencePage(buffer_instance->queue, buffer_instance->hash, buffer_instance->QNodeBuffer, pageId, isWrite, algorithm);
  Simulation_Environment *_env = Simulation_Environment::getInstance();
  int entry_position = offset * _env->entry_size;
  memcpy(temp->page + entry_position, new_entry.c_str(), _env->entry_size);
  temp->dirty = true;
  return 1;
}

int WorkloadExecutor::unpin(Buffer* buffer_instance, int pageId)
{
  // This is optional
  return -1;
}

int WorkloadExecutor::flush_all(Buffer* buffer_instance, int algorithm)
{
  // QNode *temp = buffer_instance->queue->front;
  // while(temp != NULL) {
  //   if(temp->dirty == true) {
  //     buffer_instance->write_io++;
  //     // write_back_to_disk(temp->pageId, temp->page);
  //   }
  //   temp = temp->next;
  // }
  return 1;
}

long Buffer::time_diff(Timeval end, Timeval start)
{
  long seconds;
  long micro_seconds;
  long diff_micro_seconds;
  seconds = end.tv_sec - start.tv_sec;
  micro_seconds = end.tv_usec - start.tv_usec;
  diff_micro_seconds = seconds * 1000000 + micro_seconds;
  assert(diff_micro_seconds > 0);
  return diff_micro_seconds;
}


int Buffer::SIEVE()
{
  if(hand == NULL) {
    hand = queue->rear;
  }
  bool moved = false;
  while(hand->visit == true) {
    moved = true;
    hand->visit = false;
    hand = hand->prev;
    if(hand == NULL) {
      hand = queue->rear;
    }
  }
  QNode *temp = hand;
  
  if(temp->dirty == true) {
    write_io++;
    write_back_to_disk(temp->pageId, temp->page);
    deQueue(queue, temp);
  }
  else {
    deQueue(queue, temp);
  }

  hand = hand->prev;
  if(hand == NULL) {
    hand = queue->rear;
  }
  if(moved == false) {
    stay_time ++;
  }
  else {
    stay_time = 0;
  }
  QNodeBuffer->push_back(temp);
  hash->array[temp->pageId] = NULL;
  if(isQueueEmpty(queue)) {
    hand = NULL;
  }
  return 1;
}

int Buffer::SIEVE_stay()
{
  if(hand == NULL) {
    hand = queue->rear;
  }
  bool moved = false;
  while(hand->visit == true) {
    moved = true;
    hand->visit = false;
    hand = hand->prev;
    if(hand == NULL) {
      hand = queue->rear;
    }
  }
  QNode *temp = hand;
  
  if(temp->dirty == true) {
    write_io++;
    write_back_to_disk(temp->pageId, temp->page);
    deQueue(queue, temp);
  }
  else {
    deQueue(queue, temp);
  }

  hand = hand->prev;
  if(hand == NULL) {
    hand = queue->rear;
  }
  if(moved == false) {
    stay_time ++;
  }
  else {
    stay_time = 0;
  }
  QNodeBuffer->push_back(temp);
  hash->array[temp->pageId] = NULL;
  if(isQueueEmpty(queue)) {
    hand = NULL;
  }
  return 1;
}

int Buffer::SIEVE_pos()
{
  if(hand == NULL) {
    hand = queue->rear;
    hand_position = max_buffer_size;
  }
  bool moved = false;
  while(hand->visit == true) {
    moved = true;
    hand->visit = false;
    hand = hand->prev;
    hand_position--;
    if(hand == NULL) {
      hand = queue->rear;
      hand_position = max_buffer_size;
    }
  }
  QNode *temp = hand;
  
  if(temp->dirty == true) {
    write_io++;
    write_back_to_disk(temp->pageId, temp->page);
    deQueue(queue, temp);
  }
  else {
    deQueue(queue, temp);
  }

  hand = hand->prev;
  if(hand == NULL) {
    hand = queue->rear;
  }
  if(moved == false) {
    stay_time ++;
  }
  else {
    stay_time = 0;
  }
  QNodeBuffer->push_back(temp);
  hash->array[temp->pageId] = NULL;
  if(isQueueEmpty(queue)) {
    hand = NULL;
  }
  return 1;
}

int Buffer::SIEVE_g()
{
  if(hand == NULL) {
    hand = queue->rear;
  }
  bool moved = false;
  while(hand->visit == true) {
    moved = true;
    hand->visit = false;
    hand = hand->prev;
    if(hand == NULL) {
      hand = queue->rear;
    }
  }
  QNode *temp = hand;
  
  if(temp->dirty == true) {
    write_io++;
    write_back_to_disk(temp->pageId, temp->page);
    deQueue(queue, temp);
  }
  else {
    deQueue(queue, temp);
  }

  hand = hand->prev;
  if(hand == NULL) {
    hand = queue->rear;
  }
  QNodeBuffer->push_back(temp);
  if(g_queue->size() == g_size)
  {
    g_hash->array[g_queue->back()] --;
    assert(g_hash->array[g_queue->back()] >= 0);
    g_queue->pop_back();
    
  }
  // g_queue->push(temp);
  g_queue->push_front(temp->pageId);
  g_hash->array[temp->pageId]++;
  hash->array[temp->pageId] = NULL;
  if(isQueueEmpty(queue)) {
    hand = NULL;
  }
  return 1;
}

int Buffer::SIEVE_k()
{
  if(hand == NULL) {
    hand = queue->rear;
  }
  bool moved = false;
  while(hand->useTime > 0) {
    hand->useTime --;
    hand = hand->prev;
    if(hand == NULL) {
      hand = queue->rear;
    }
  }
  QNode *temp = hand;
  
  if(temp->dirty == true) {
    write_io++;
    write_back_to_disk(temp->pageId, temp->page);
    deQueue(queue, temp);
  }
  else {
    deQueue(queue, temp);
  }

  hand = hand->prev;
  if(hand == NULL) {
    hand = queue->rear;
  }
  QNodeBuffer->push_back(temp);
  hash->array[temp->pageId] = NULL;
  if(isQueueEmpty(queue)) {
    hand = NULL;
  }
  return 1;
}

int Buffer::LRU()
{
  if(queue->rear->dirty == true) {
    write_io++;
    write_back_to_disk(queue->rear->pageId, queue->rear->page);
  }
  QNodeBuffer->push_back(queue->rear);
  hash->array[queue->rear->pageId] = NULL;
  deQueue(queue, queue->rear);
  return 1;
}

int Buffer::CFLRU()
{
  QNode *temp = queue->rear;
  for(int offset = 0; temp != NULL && offset < queue->size / 3; offset ++) {
    if(temp->dirty == false) {
      QNodeBuffer->push_back(temp);
      hash->array[temp->pageId] = NULL;
      deQueue(queue, temp);
      return 1;
    }
    temp = temp->prev;
  }
  if(queue->rear->dirty == true) {
    write_io++;
    write_back_to_disk(queue->rear->pageId, queue->rear->page);
  }
  QNodeBuffer->push_back(queue->rear);
  hash->array[queue->rear->pageId] = NULL;
  deQueue(queue, queue->rear);
  return 1;
}
int Buffer::LRUWSR()
{
  while(1) {
    if(queue->rear->dirty == false) {
      QNodeBuffer->push_back(queue->rear);
      hash->array[queue->rear->pageId] = NULL;
      deQueue(queue, queue->rear);
      break;
    }
    if(queue->rear->visit == true) {
      write_io++;
      write_back_to_disk(queue->rear->pageId, queue->rear->page);
      QNodeBuffer->push_back(queue->rear);
      hash->array[queue->rear->pageId] = NULL;
      deQueue(queue, queue->rear);
      break;
    }
    else {
      queue->rear->visit = true;
      QNode *temp = queue->rear;
      deQueue(queue, temp);
      enQueue(queue, temp);
    }
  }
  return 1;
}

int Buffer::CLOCK()
{
  if(hand == NULL) {
    hand = queue->front;
  }
  while(hand->useTime > 0) {
    hand->useTime--;
    hand = hand->next;
    if(hand == NULL) {
      hand = queue->front;
    }
  }
  
  QNode *temp = hand;

  if(temp->dirty == true) {
    write_io++;
    write_back_to_disk(temp->pageId, temp->page);
  }

  hash->array[temp->pageId] = NULL;
  
  return 1;
}

int Buffer::printBuffer()
{
  return -1;
}

int Buffer::printStats()
{
  Simulation_Environment* _env = Simulation_Environment::getInstance();
  cout << "******************************************************" << endl;
  cout << "Printing Stats..." << endl;
  cout << "Algorithm: " << _env->algorithm << endl;
  cout << "Number of operations: " << _env->num_operations << endl;
  cout << "Buffer Hit: " << buffer_hit << endl;
  cout << "Buffer Miss: " << buffer_miss << endl;
  cout << "Hit Ratio: " << (float)buffer_hit / _env->num_operations << endl;
  cout << "Read IO: " << read_io << endl;
  cout << "Write IO: " << write_io << endl;  
  cout << "Disk IO Time (ms): " << read_lat/1000 + write_lat/1000 << endl;
  cout << "******************************************************" << endl;

  buffer_instance = 0;

  return 0;
}

int Buffer::get_hit()
{
  int ret = buffer_hit;
  buffer_hit = 0;
  return ret;
}

int Buffer::hand_pos()
{
  QNode *temp = hand;
  int pos = 0;
  while(temp != NULL) {
    pos ++;
    temp = temp->prev;
  }
  return pos - 1;
}
