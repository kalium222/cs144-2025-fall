#include "reassembler.hh"
#include <cstdint>

using namespace std;

void Reassembler::insert( uint64_t first_index, string data, bool is_last_substring )
{
  if ( cache_.contains( first_index ) ) {
    // TODO: how?
    return;
  }
  cache_.emplace( first_index, std::move( data ) );

  auto ack = writer().bytes_pushed();
  while ( !cache_.empty() && cache_.begin()->first == ack ) {
    output_.writer().push( std::move( cache_.begin()->second ) );
    cache_.erase( cache_.begin() );
    ack++;
  }

  if ( is_last_substring )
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
