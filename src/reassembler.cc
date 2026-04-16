#include "reassembler.hh"
#include <cstdint>

using namespace std;

void Reassembler::insert( uint64_t first_index, string data, bool is_last_substring )
{
  auto ack = writer().bytes_pushed();
  auto capacity_end = ack + writer().available_capacity();

  // NOTE: cut the data into the range
  auto data_head = first_index;
  auto data_end = first_index + data.size();
  if ( data_end > capacity_end )
    is_last_substring = false;
  data_head = max( first_index, ack );
  data_end = min( data_end, capacity_end );
  if ( data_head > data_end )
    return;
  data = data.substr( data_head - first_index, data_end - data_head );

  // NOTE: merge
  // NOTE: find the least entry that overlap with [data_head, data_end)
  auto it = cache_.lower_bound( data_head );
  if ( it != cache_.begin() ) {
    it--;
    if ( it->first + it->second.size() <= data_head )
      it++;
  }
  while ( it != cache_.end() && it->first <= data_end ) {
    uint64_t it_head = it->first;
    uint64_t it_end = it_head + it->second.size();
    if ( it_head < data_head && it_end <= data_end ) {
      data = it->second.substr( 0, data_head - it_head ).append( data );
      data_head = it_head;
    } else if ( it_head >= data_head && it_end > data_end ) {
      data = data.append( it->second.substr( data_end - it_head ) );
    } else if ( it_head < data_head && it_end > data_end ) {
      return;
    }
    it = cache_.erase( it );
  }

  cache_.emplace( data_head, std::move( data ) );

  if ( is_last_substring )
    get_last_substring_ = true;

  while ( !cache_.empty() && cache_.begin()->first == writer().bytes_pushed() ) {
    const auto& p = cache_.begin();
    output_.writer().push( std::move( p->second ) );
    cache_.erase( cache_.begin() );
  }
  if ( get_last_substring_ && cache_.empty() )
    output_.writer().close();
}

// How many bytes are stored in the Reassembler itself?
// This function is for testing only; don't add extra state to support it.
uint64_t Reassembler::count_bytes_pending() const
{
  uint64_t res { 0 };
  for ( const auto& pair : cache_ )
    res += pair.second.size();
  return res;
}
