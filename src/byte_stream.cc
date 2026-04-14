#include "byte_stream.hh"

using namespace std;

ByteStream::ByteStream( uint64_t capacity ) : capacity_( capacity ) {}

void Writer::push( string data )
{
  if ( data.empty() )
    return;
  if ( available_capacity() == 0 )
    return;
  if ( data.size() > available_capacity() ) {
    data.resize( available_capacity() );
  }
  size_ += data.size();
  bytes_pushed_ += data.size();
  buffer_.emplace( std::move( data ) );
}

void Writer::close()
{
  closed_ = true;
}

bool Writer::is_closed() const
{
  return closed_;
}

uint64_t Writer::available_capacity() const
{
  return capacity_ - size_;
}

uint64_t Writer::bytes_pushed() const
{
  return bytes_pushed_;
}

string_view Reader::peek() const
{
  if ( buffer_.empty() )
    return {};
  else
    return string_view( buffer_.front().begin() + peek_offset_, buffer_.front().end() );
}

void Reader::pop( uint64_t len )
{
  while ( len > 0 && !buffer_.empty() ) {
    const uint64_t current_len = buffer_.front().size() - peek_offset_;
    if ( len < current_len ) {
      peek_offset_ += len;
      size_ -= len;
      bytes_popped_ += len;
      len = 0;
    } else {
      size_ -= current_len;
      bytes_popped_ += current_len;
      len -= current_len;
      buffer_.pop();
      peek_offset_ = 0;
    }
  }
}

bool Reader::is_finished() const
{
  return closed_ and size_ == 0;
}

uint64_t Reader::bytes_buffered() const
{
  return size_;
}

uint64_t Reader::bytes_popped() const
{
  return bytes_popped_;
}
