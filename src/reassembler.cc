#include "reassembler.hh"
#include <cstdint>

using namespace std;

void Reassembler::insert( uint64_t first_index, string data, bool is_last_substring )
{
  auto ack = writer().bytes_pushed();
  auto capacity_end = ack + writer().available_capacity();
  if ( first_index >= capacity_end ) {
    return;
  } else {
    auto max_len = capacity_end - first_index;
    if ( max_len < data.size() ) {
      data.resize( max_len );
      is_last_substring = false;
    }
  }
  if ( first_index < ack ) {
    auto overlap = ack - first_index;
    if ( overlap >= data.size() )
      return;
    else {
      data.erase( 0, overlap );
      first_index = ack;
    }
  }
  if ( cache_.contains( first_index ) ) {
    // NOTE: assume there is no dup
    return;
  }
  cache_.emplace( first_index, std::move( data ) );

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
