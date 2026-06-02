#include "address.hh"
#include "socket.hh"
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace std;

class RawSocket : public DatagramSocket
{
public:
  RawSocket() : DatagramSocket( AF_INET, SOCK_RAW, IPPROTO_RAW ) {}
};

static void make_checksum( string& header )
{
  uint32_t buffer {};
  for ( int i = 0; i < static_cast<int>( header.size() ); i += 2 ) {
    buffer += static_cast<uint8_t>( header[i] ) << 8 | static_cast<uint8_t>( header[i + 1] );
  }
  while ( buffer >> 16 ) {
    buffer = ( buffer & 0xffff ) + ( buffer >> 16 );
  }
  auto temp = static_cast<uint16_t>( ~buffer );
  header[10] = static_cast<char>( temp >> 8 );
  header[11] = static_cast<char>( temp & 0xff );
}

static string make_ip_packet( const Address& src, const Address& dst, int16_t protocol, string payload )
{
  // manually handle to big endian
  string header {};
  // Version, IHL(Internet Head Length)
  header.push_back( static_cast<char>( 0x45 ) );
  // DSCP, ECN
  header.push_back( static_cast<char>( 0x00 ) );
  // Total length
  uint32_t total_length = 20 + payload.size();
  header.push_back( static_cast<char>( total_length >> 8 ) );
  header.push_back( static_cast<char>( total_length & 0xff ) );
  // Identification
  header.push_back( static_cast<char>( 0x00 ) );
  header.push_back( static_cast<char>( 0x00 ) );
  // Flag, Fragment Offset
  header.push_back( static_cast<char>( 0x00 ) );
  header.push_back( static_cast<char>( 0x00 ) );
  // ttl, protocol
  header.push_back( static_cast<char>( uint16_t( 16 ) ) );
  header.push_back( static_cast<char>( protocol ) );
  // set checksum 0
  header.push_back( static_cast<char>( 0x00 ) );
  header.push_back( static_cast<char>( 0x00 ) );
  // src
  auto src_ip_num = src.ipv4_numeric();
  header.push_back( static_cast<char>( src_ip_num >> 24 ) );
  header.push_back( static_cast<char>( ( src_ip_num >> 16 ) & 0xff ) );
  header.push_back( static_cast<char>( ( src_ip_num >> 8 ) & 0xff ) );
  header.push_back( static_cast<char>( src_ip_num & 0xff ) );
  // dst
  auto dst_ip_num = dst.ipv4_numeric();
  header.push_back( static_cast<char>( dst_ip_num >> 24 ) );
  header.push_back( static_cast<char>( ( dst_ip_num >> 16 ) & 0xff ) );
  header.push_back( static_cast<char>( ( dst_ip_num >> 8 ) & 0xff ) );
  header.push_back( static_cast<char>( dst_ip_num & 0xff ) );
  make_checksum( header );
  return header + payload;
}

int main( int argc, char* argv[] )
{
  // construct an Internet or user datagram here, and send using the RawSocket as in the Jan. 10 lecture
  if ( argc < 3 ) {
    cerr << "Usage: " << argv[0] << " protocol_num dst_ip [payload]" << endl;
    return EXIT_FAILURE;
  }
  string payload {};
  int16_t protocol_num = static_cast<int16_t>( stoi( argv[1] ) );
  auto dst = Address( argv[2] );
  auto src = Address( "192.168.1.218" );

  for ( int i = 3; i < argc; i++ ) {
    payload.append( argv[i] );
    payload.push_back( ' ' );
  }
  if ( !payload.empty() )
    payload.pop_back();

  auto socket = RawSocket();
  auto packet = make_ip_packet( src, dst, protocol_num, payload );
  socket.sendto(dst, packet);
}
