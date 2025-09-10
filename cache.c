#include "cache.h"
#include "dogfault.h"
#include <assert.h>
#include <ctype.h>
#include <getopt.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// DO NOT MODIFY THIS FILE. INVOKE AFTER EACH ACCESS FROM runTrace
void print_result(result r) {
  if (r.status == CACHE_EVICT)
    printf(" [status: miss eviction, victim_block: 0x%llx, insert_block: 0x%llx]",
           r.victim_block_addr, r.insert_block_addr);
  if (r.status == CACHE_HIT)
    printf(" [status: hit]");
  if (r.status == CACHE_MISS)
    printf(" [status: miss, insert_block: 0x%llx]", r.insert_block_addr);
}

/* This is the entry point to operate the cache for a given address in the trace file.
 * First, is increments the global lru_clock in the corresponding cache set for the address.
 * Second, it checks if the address is already in the cache using the "probe_cache" function.
 * If yes, it is a cache hit:
 *     1) call the "hit_cacheline" function to update the counters inside the hit cache 
 *        line, including its lru_clock and access_counter.
 *     2) record a hit status in the return "result" struct and update hit_count 
 * Otherwise, it is a cache miss:
 *     1) call the "insert_cacheline" function, trying to find an empty cache line in the
 *        cache set and insert the address into the empty line. 
 *     2) if the "insert_cacheline" function returns true, record a miss status and the
          inserted block address in the return "result" struct and update miss_count
 *     3) otherwise, if the "insert_cacheline" function returns false:
 *          a) call the "victim_cacheline" function to figure which victim cache line to 
 *             replace based on the cache replacement policy (LRU and LFU).
 *          b) call the "replace_cacheline" function to replace the victim cache line with
 *             the new cache line to insert.
 *          c) record an eviction status, the victim block address, and the inserted block
 *             address in the return "result" struct. Update miss_count and eviction_count.
 */
result operateCache(const unsigned long long address, Cache *cache) {
  /* YOUR CODE HERE */
  result r;
  unsigned long long set_index = cache_set(address, cache);
  Set *set = &cache->sets[set_index];

  set->lru_clock++;  // increment global LRU clock

  if(probe_cache(address, cache)){
    hit_cacheline(address, cache);
    cache->hit_count++;  // update hit count
    r.status = CACHE_HIT;  // record hit status
  }
  else{
    if(insert_cacheline(address, cache)){
      cache->miss_count++;  // update miss count
      r.status = CACHE_MISS;  // record miss status
      r.insert_block_addr = address_to_block(address, cache);
    }
    else{
      unsigned long long victim_block_addr = victim_cacheline(address, cache);  // figure which victim cache line to replace
      replace_cacheline(victim_block_addr, address, cache);  // replace victim cache line with new cache line to insert
      cache->miss_count++;  // update miss count
      cache->eviction_count++;  // update eviction count
      r.status = CACHE_EVICT; // record evict status
      r.victim_block_addr = victim_block_addr;
      r.insert_block_addr = address_to_block(address, cache);
    }
  }
  return r;
}

// HELPER FUNCTIONS USEFUL FOR IMPLEMENTING THE CACHE
// Given an address, return the block (aligned) address,
// i.e., byte offset bits are cleared to 0
unsigned long long address_to_block(const unsigned long long address,
                                const Cache *cache) {
  /* YOUR CODE HERE */
  return (address >> cache->blockBits) << cache->blockBits;
}

// Return the cache tag of an address
unsigned long long cache_tag(const unsigned long long address,
                             const Cache *cache) {
  /* YOUR CODE HERE */
  unsigned long long one = 1;
  unsigned long long tag = address & ~((one << (cache->blockBits + cache->setBits)) - 1);
  tag = tag >> (cache->blockBits + cache->setBits);
  return tag;
}

// Return the cache set index of the address
unsigned long long cache_set(const unsigned long long address,
                             const Cache *cache) {
  /* YOUR CODE HERE */
  unsigned long long block = ((1 << cache->blockBits) - 1);
  unsigned long long set = address & (((1 << (cache->blockBits + cache->setBits)) - 1) & ~block);
  set = set >> (cache->blockBits);
  return set;
}

// Check if the address is found in the cache. If so, return true. else return false.
bool probe_cache(const unsigned long long address, const Cache *cache) {
  /* YOUR CODE HERE */
  // grab tag and set index from address
  unsigned long long set_index = cache_set(address, cache);
  unsigned long long tag = cache_tag(address, cache);
  Set *set = &cache->sets[set_index];  // grab the set from set index

  for(int i = 0; i < cache->linesPerSet; i++){  // iterates through all lines in the set
    if(set->lines[i].valid && set->lines[i].tag == tag){  // if the line is valid, and tag matches, return true
      return true;
    }
  }
  return false;
}

// Access address in cache. Called only if probe is successful.
// Update the LRU (least recently used) or LFU (least frequently used) counters.
void hit_cacheline(const unsigned long long address, Cache *cache){
  /* YOUR CODE HERE */
  unsigned long long set_index = cache_set(address, cache);
  unsigned long long tag = cache_tag(address, cache);
  Set *set = &cache->sets[set_index];

  // incremeent global LRU clock for set
  ++set->lru_clock;

  // for loop to find the line that got hit
  for(int i = 0; i < cache->linesPerSet; i++){
    if(set->lines[i].valid && set->lines[i].tag == tag){  // if line valid and tag matches
      // set line LRU time to current time
      set->lines[i].lru_clock = (set->lru_clock);
      
      // increment access counter if LFU replacement policy is active
      if(cache->lfu){
        ++set->lines[i].access_counter;
      }
      break;
    }
  }
 }

/* This function is only called if probe_cache returns false, i.e., the address is
 * not in the cache. In this function, it will try to find an empty (i.e., invalid)
 * cache line for the address to insert. 
 * If it found an empty one:
 *     1) it inserts the address into that cache line (marking it valid).
 *     2) it updates the cache line's lru_clock based on the global lru_clock 
 *        in the cache set and initiates the cache line's access_counter.
 *     3) it returns true.
 * Otherwise, it returns false.  
 */ 
bool insert_cacheline(const unsigned long long address, Cache *cache) {
  /* YOUR CODE HERE */
  unsigned long long set_index = cache_set(address, cache);
  unsigned long long tag = cache_tag(address, cache);
  Set *set = &cache->sets[set_index];

  for(int i = 0; i < cache->linesPerSet; i++){
    if(!set->lines[i].valid){   // if line is invalid, meaning empty
      set->lines[i].valid = true;  // mark valid
      set->lines[i].tag = tag;
      set->lines[i].block_addr = address_to_block(address, cache);
      set->lines[i].lru_clock = ++set->lru_clock;  // update line's LRU clock based on global LRU clock
      set->lines[i].access_counter = 1;  // initiate access counter
      return true;
    }
  }
   return false;
}

// If there is no empty cacheline, this method figures out which cacheline to replace
// depending on the cache replacement policy (LRU and LFU). It returns the block address
// of the victim cacheline; note we no longer have access to the full address of the victim
unsigned long long victim_cacheline(const unsigned long long address,
                                const Cache *cache) {
  /* YOUR CODE HERE */
  unsigned long long set_index = cache_set(address, cache);
  Set *set = &cache->sets[set_index];    
  
  int victim_index = 0;
  if(cache->lfu){  // if LFU replacement policy
    unsigned long long min_access = set->lines[0].access_counter;  // assume first line is least recently used
    unsigned long long min_lru = set->lines[0].lru_clock;  // assume first line is least recently used
    for(int i = 1; i < cache->linesPerSet; i++){
      if(set->lines[i].access_counter < min_access||
         (set->lines[i].access_counter == min_access && 
          set->lines[i].lru_clock < min_lru)){  // if accessed less than current or if lru_clock is smallest (tie-breaker)
        min_access = set->lines[i].access_counter;  // set current as less accessed
        min_lru = set->lines[i].lru_clock; // update lru_clock
        victim_index = i;
      }
    }
  }
  else{  // if LRU replacement policy
    unsigned long long min_lru = set->lines[0].lru_clock;  // assume first line is least recently used
    for(int i = 1; i < cache->linesPerSet; i++){
      if(set->lines[i].lru_clock < min_lru){  // if line used less recently than current
        min_lru = set->lines[i].lru_clock;  // set current as new less recently used
        victim_index = i;
      }
    }
  }
  set->lines[victim_index].access_counter = 1;
  return set->lines[victim_index].block_addr;
}

/* Replace the victim cacheline with the new address to insert. Note for the victim cachline,
 * we only have its block address. For the new address to be inserted, we have its full address.
 * Remember to update the new cache line's lru_clock based on the global lru_clock in the cache
 * set and initiate the cache line's access_counter.
 */
void replace_cacheline(const unsigned long long victim_block_addr,
		       const unsigned long long insert_addr, Cache *cache) {
  /* YOUR CODE HERE */
  unsigned long long set_index = cache_set(insert_addr, cache);
  unsigned long long tag = cache_tag(insert_addr, cache);
  Set *set = &cache->sets[set_index];

  for(int i = 0; i < cache->linesPerSet; i++){
    if(set->lines[i].block_addr == victim_block_addr){  // if current is same as victim block address
      set->lines[i].tag = tag;
      set->lines[i].block_addr = address_to_block(insert_addr, cache);
      set->lines[i].lru_clock = ++set->lru_clock;
      set->lines[i].access_counter = 1;  // reset access counter as its first time its accessed
      return;
    }
  }

}

// allocate the memory space for the cache with the given cache parameters
// and initialize the cache sets and lines.
// Initialize the cache name to the given name 
void cacheSetUp(Cache *cache, char *name) {
  /* YOUR CODE HERE */
  int num_sets = 1 << cache->setBits;
  cache->sets = (Set *)malloc(num_sets * sizeof(Set));
  for (int i = 0; i < num_sets; i++) {
    cache->sets[i].lines = (Line *)malloc(cache->linesPerSet * sizeof(Line));
    cache->sets[i].lru_clock = 0;
    for (int j = 0; j < cache->linesPerSet; j++) {
        cache->sets[i].lines[j].valid = false;
        cache->sets[i].lines[j].lru_clock = 0;
        cache->sets[i].lines[j].access_counter = 0;
    }

  }
  cache->hit_count = 0;
  cache->miss_count = 0;
  cache->eviction_count = 0;
  cache->name = name;
  
}

// deallocate the memory space for the cache
void deallocate(Cache *cache) {
  /* YOUR CODE HERE */
  int num_sets = 1 << cache->setBits;
  for (int i=0; i < num_sets; i++) {
    free(cache->sets[i].lines);
  }
  free(cache->sets);
}

// print out summary stats for the cache
void printSummary(const Cache *cache) {
  printf("%s hits: %d, misses: %d, evictions: %d\n", cache->name, cache->hit_count,
         cache->miss_count, cache->eviction_count);
}
