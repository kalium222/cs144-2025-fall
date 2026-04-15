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
  // NOTE: merge behind
  auto behind = cache_.lower_bound( data_head );
  if ( behind != cache_.end() && behind->first < data_end ) {
    if ( behind->first + behind->second.size() > data_end ) {
      data.append( behind->second, data_end - behind->first );
    }
    cache_.erase( behind );
  }
  // NOTE: merge front
  auto front = cache_.upper_bound( data_head );
  if ( !cache_.empty() && front != cache_.begin() ) {
    front--;
    uint64_t front_end = front->first + front->second.size();
    if ( front_end <= data_head ) {
      cache_.emplace( data_head, std::move( data ) );
    } else if ( front_end < data_end ) {
      front->second.append( data, front_end - data_head );
      // TODO: then dont emplace anything
    } else {
      return;
    }
  } else {
    cache_.emplace( data_head, std::move( data ) );
  }

  if ( is_last_substring )
    get_last_substring_ = true;

  while ( !cache_.empty() && cache_.begin()->first <= writer().bytes_pushed() ) {
    const auto& p = cache_.begin();
    output_.writer().push( std::move( p->second.erase( 0, writer().bytes_pushed() - p->first ) ) );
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
