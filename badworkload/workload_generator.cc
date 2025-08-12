#include <sstream>
#include <iostream>
#include <sys/time.h>
#include <unistd.h>
#include <fstream>
#include <string>
#include <cstring>

#include "workload_generator.h"
#include "parameter.h"
using namespace std;


const char value_alphanum[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

std::string get_random_entry(const int entry_size) {
    char *s = new char[(int)entry_size];
    for (int i = 0; i < entry_size; ++i) {
        s[i] = value_alphanum[rand() % (sizeof(value_alphanum) - 1)];
    }
    s[entry_size] = '\0';
    return s;
}

void fill_raw_data(long num_pages, int entry_size) {
  ofstream raw_data_file("rawdata_database.dat", std::ofstream::binary);
  // ofstream raw_data_file_cp("rawdata_database_cp.dat", std::ofstream::binary);
  int entries_per_page = PAGE_SIZE/entry_size;
  char buffer[PAGE_SIZE];
  string tmp_entry;
  //srand(time(0));
  for(long i = 0; i < num_pages; i++) {
    memset(buffer, 0, PAGE_SIZE);
    for(int j = 0; j < entries_per_page; j++) {
	tmp_entry = get_random_entry(entry_size);
	strcpy(buffer+j*entry_size, tmp_entry.c_str());
	tmp_entry.clear();
    }
    raw_data_file.write((char*)&buffer[0], PAGE_SIZE);

    // raw_data_file_cp.write((char*)&buffer[0], PAGE_SIZE);
  }
  raw_data_file.flush();
  raw_data_file.close();

  // raw_data_file_cp.flush();
  // raw_data_file_cp.close();
}

int WorkloadGenerator::generateWorkload() {
  
  // This method generates the workload
  // However, this considers pinning is disabled.
  // If you want to enforce pin/unpin, you might need to modify this file

  ofstream workload_file;
  workload_file.open("workload4.txt");
  Simulation_Environment* _env = Simulation_Environment::getInstance();

  if (_env->simulation_on_disk) {
    // With this mode on, fill the database file "rawdata_database.dat"
    // with specified number of pages using fixed-length entries
    // fill_raw_data(_env->disk_size_in_pages, _env->entry_size);
  }
  // return 0;
  int pageId;
  int endPageId = _env->disk_size_in_pages*(_env->skewed_data_perct/100);
  int entries_per_page = PAGE_SIZE/_env->entry_size;
  int offset; // the ordinal number of a entry, also known as the offset
  string tmp_new_entry;
  //cout << "Printing Workload..." << endl;
  srand(time(0));
  // for(int i = 0; i < 200000; i++) {
  //   int typeDecider = rand() % 100;  
  //   int skewed = rand() % 20000;
  //   pageId = skewed;
  //   offset = rand() % entries_per_page;
  //   workload_file << "R " << pageId << " " << offset << std::endl;
  // }
  int las = 0;
  int llas = 0;
  int ad = 0;
  for (int workload = 0; workload < 20; workload++) {
    // for(int i = 0; i < 200000; i++) {
    //   int typeDecider = rand() % 100;  
    //   int skewed = rand() % 20000;
    //   pageId = 20000 * workload + skewed;
    //   offset = rand() % entries_per_page;
    //   workload_file << "R " << pageId << " " << offset << std::endl;
    // }
    // for(int i = 0; i < 200000 / 2; i++) {
    //   int typeDecider = rand() % 100;  
    //   int skewed = rand() % 20000;
    //   pageId = 20000 * workload + skewed;
    //   offset = rand() % entries_per_page;
    //   workload_file << "R " << pageId << " " << offset << std::endl;
    // }
    if(workload >= 10)
      ad = 1000;
    for(int i = 0; i < 1000; i++) {
      // int typeDecider = rand() % 100;
      // if(typeDecider < 10){
      //   pageId = 100 + rand() % 900;
      // }
      // else{
      //   pageId = rand() % 100;
      // }
      // llas = las;
      // las = pageId;
      // while(1)
      // {
      //   pageId = rand() % 1000 + ad;
      //   if(pageId != llas && pageId != las){
      //     break;
      //   }
      // }

      pageId = rand() % 10000;

      // if(workload > 10){
      //   pageId = rand() % 2000;
      // }
      // else {
      //   pageId = rand() % 1000;
      // }
      
      // int skewed = rand() % 500;
      
      // pageId = 20000 * workload + skewed;
      offset = rand() % entries_per_page;
      // if(i % 2 == 0 && workload != 49) {
      //   pageId += 20000;
      // }
      workload_file << "R " << pageId << " " << offset << std::endl;
    }
  }
  
  workload_file.close();

  return 1;
}
