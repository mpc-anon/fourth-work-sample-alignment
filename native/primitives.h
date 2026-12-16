// Multi-party fourth-work alignment: concrete primitives and secure output reconstruction.
// Third-party cryptographic operations are provided by volePSI/libOTe.
#include "volePSI/Paxos.h"
#include "volePSI/RsOpprf.h"
#include "volePSI/GMW/Gmw.h"
#include "libOTe/TwoChooseOne/Iknp/IknpOtExtSender.h"
#include "libOTe/TwoChooseOne/Iknp/IknpOtExtReceiver.h"
#include "cryptoTools/Crypto/RandomOracle.h"
#include "cryptoTools/Common/CuckooIndex.h"
#include "coproto/Socket/AsioSocket.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <set>
#include <thread>
#include <future>
#include <sys/resource.h>
using namespace volePSI;
using oc::block;
using oc::PRNG;
using oc::u64;
using Socket=coproto::Socket;
using Clock=std::chrono::steady_clock;
using Blocks=std::vector<block>;
template<class T> void tx(Socket& s,T& v){macoro::sync_wait(s.send(v));}
template<class T> void rx(Socket& s,T& v){macoro::sync_wait(s.recv(v));}
void sendblocks(Socket& s,Blocks& v){
 if(v.empty())return; // Public zero length: no transport operation on either side.
 // An rvalue span is only enqueued by coproto. Flush before v can be destroyed
 // or modified, especially the ordinary party's refreshed OKVS vector.
 macoro::sync_wait(s.send(oc::span<block>(v)));macoro::sync_wait(s.flush());
}
void recvblocks(Socket& s,Blocks& v){if(v.empty())return;macoro::sync_wait(s.recv(oc::span<block>(v)));}
std::string hex(block b){std::ostringstream s; for(unsigned i=0;i<16;++i)s<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(b.get<oc::u8>(i));return s.str();}
block unhex(const std::string& h){if(h.size()!=32 || h.find_first_not_of("0123456789abcdef")!=std::string::npos)throw std::runtime_error("128-bit lowercase hex identifier required");block b;for(unsigned i=0;i<16;++i)b.set<oc::u8>(i,std::stoul(h.substr(2*i,2),nullptr,16));return b;}
Blocks load(const std::string& path){std::ifstream f(path);if(!f)throw std::runtime_error("input unavailable");Blocks v;std::set<std::string> seen;for(std::string h;std::getline(f,h);){if(h.empty())continue;if(!seen.insert(h).second)throw std::runtime_error("duplicate input");v.push_back(unhex(h));}return v;}
Socket connect(int port,bool server){std::string a="127.0.0.1:"+std::to_string(port);if(server)return coproto::asioConnect(a,true);for(int j=0;;++j){try{return coproto::asioConnect(a,false);}catch(...){if(j>999)throw;std::this_thread::sleep_for(std::chrono::milliseconds(10));}}}
struct Stats{
 std::string mode;int role;u64 entries=0, calls=0;std::vector<std::pair<std::string,double>> phases;
 void phase(const std::string& s,Clock::time_point t){phases.emplace_back(s,std::chrono::duration<double>(Clock::now()-t).count());}
};
// Domain separation makes the batch index part of an OPPRF key. Every logical
// (batch,set-element) pair is materialized. Chunking bounds memory, NOT work.
block tagged(const char* domain,u64 k,block x){oc::RandomOracle h(16);h.Update(domain,std::strlen(domain));h.Update(k);h.Update(x);block out;h.Final(out);return out;}
// Worker tasks read immutable keys/masks and write disjoint rows. PRNG use
// remains on the calling thread; no random generator is shared with workers.
template<class F> void parallel_rows(u64 rows,u64 threads,bool enabled,F fn){
 const auto workers=std::min(rows,threads);
 if(!enabled||workers<2){for(u64 k=0;k<rows;++k)fn(k);return;}
 std::vector<std::future<void>> jobs;
 for(u64 w=0;w<workers;++w){const auto a=rows*w/workers,b=rows*(w+1)/workers;
  jobs.push_back(std::async(std::launch::async,[&,a,b]{for(u64 k=a;k<b;++k)fn(k);}));}
 for(auto& job:jobs)job.get();
}
Blocks bopprf(bool sender,Socket& s,Blocks& own,u64 queryCount,u64 setCount,PRNG& prng,u64 threads,u64 maxEntries,const char* domain,Stats& stats,bool parallelKeys=false){
 Blocks out(queryCount);
 const u64 width=std::max<u64>(1,setCount);
 const u64 chunk=std::max<u64>(1,maxEntries/width);
 for(u64 start=0;start<queryCount;start+=chunk){
  u64 len=std::min(chunk,queryCount-start), count=len*width;
  if(sender){
   Blocks keys(count),values(count);
   for(u64 k=0;k<len;++k)out[start+k]=prng.get();
   parallel_rows(len,threads,parallelKeys&&count>=4096,[&](u64 k){for(u64 j=0;j<width;++j){
    // An empty sender set uses a separate, unreachable dummy-key namespace.
    keys[k*width+j]=setCount?tagged(domain,start+k,own[j]):tagged("empty-set-dummy",start+k,oc::ZeroBlock);
    values[k*width+j]=out[start+k];
   }});
   RsOpprfSender op;macoro::sync_wait(op.send(len,keys,oc::span<block>(values),prng,threads,s));
  }else{
   Blocks q(len),v(len);for(u64 k=0;k<len;++k)q[k]=tagged(domain,start+k,own[start+k]);
   RsOpprfReceiver op;macoro::sync_wait(op.receive(count,q,oc::span<block>(v),prng,threads,s));
   std::copy(v.begin(),v.end(),out.begin()+start);
  }
  ++stats.calls;stats.entries+=count;
 }
 return out;
}
struct Layout{
 block seed;u64 n;
 std::vector<u64> mapping;
 std::vector<u64> hashIndex;
 Blocks queries;
 Layout(u64 inputSize):n(inputSize){}
 u64 slots()const{oc::CuckooIndex<> c;c.init(std::max<u64>(8,n),40,0,3);return c.mNumBins;}
 void build(Blocks& items,PRNG& prng){
  seed=prng.get();oc::CuckooIndex<> c;c.init(std::max<u64>(8,n),40,0,3);
  if(n)c.insert(items,seed);
  Blocks hh(items.size());oc::AES(seed).hashBlocks(items,hh);oc::Matrix<oc::u32> where(items.size(),3);if(n)c.computeLocations(hh,where);
  queries.resize(c.mNumBins);hashIndex.resize(c.mNumBins,0);mapping.resize(n);
  for(u64 i=0;i<c.mBins.size();++i){auto& b=c.mBins[i];if(b.isEmpty())queries[i]=prng.get();else{if(where(b.idx(),b.hashIdx())!=i)throw std::runtime_error("cuckoo location invariant failed");queries[i]=items[b.idx()];hashIndex[i]=b.hashIdx();mapping[b.idx()]=i;}}
 }
};
// Optional concrete refinement: receiver cuckoo bins, sender three locations.
// Alpha is independent per BIN; mask/ROT/GMW arrays use this same bin order.
// This refines Fig.7 and is not silently substituted for the literal listing.
Blocks bucket_opprf(bool sender,Socket& s,Blocks& own,Layout& layout,PRNG& prng,u64 threads,const char* domain,Stats& stats){
 const auto nb=layout.slots();Blocks out(nb);
 if(sender){
  for(auto& a:out)a=prng.get();
  oc::CuckooIndex<> c;c.init(std::max<u64>(8,layout.n),40,0,3);
  Blocks hashed(own.size());oc::AES(layout.seed).hashBlocks(own,hashed);
  oc::Matrix<oc::u32> loc(own.size(),3);if(own.size())c.computeLocations(hashed,loc);
  Blocks keys,values;keys.reserve(3*own.size()+1);values.reserve(3*own.size()+1);
  for(u64 j=0;j<own.size();++j)for(u64 h=0;h<3;++h){
   auto bin=loc(j,h);
   keys.push_back(tagged(domain,3*bin+h,own[j]));values.push_back(out[bin]);
  }
  if(keys.empty()){keys.push_back(tagged("empty-set-dummy",0,oc::ZeroBlock));values.push_back(prng.get());}
  u64 count=keys.size();tx(s,count);RsOpprfSender op;macoro::sync_wait(op.send(nb,keys,oc::span<block>(values),prng,threads,s));stats.entries+=count;
 }else{
  Blocks q(nb);for(u64 i=0;i<nb;++i)q[i]=tagged(domain,3*i+layout.hashIndex[i],layout.queries[i]);
  u64 count;rx(s,count);RsOpprfReceiver op;macoro::sync_wait(op.receive(count,q,oc::span<block>(out),prng,threads,s));stats.entries+=count;
 }
 ++stats.calls;return out;
}
// A concrete bssPMT: programmable membership shares followed by GMW is-zero.
// Neither role reconstructs the bit. It adds a <=2^-128 random equality error.
oc::BitVector bsspmt(bool sender,Socket& s,Blocks& own,u64 nq,u64 ns,PRNG& prng,u64 threads,u64 cap,Stats& stats,Layout* layout,bool parallelKeys=false){
 auto local=layout?bucket_opprf(sender,s,own,*layout,prng,threads,"bssPMT",stats):bopprf(sender,s,own,nq,ns,prng,threads,cap,"bssPMT",stats,parallelKeys);
 oc::BitVector bits(nq);
 if(!nq)return bits;
 auto cir=isZeroCircuit(128);Gmw g;
 g.init(nq,cir,threads,sender?1:0,prng.get());
 g.setInput<block>(0,oc::MatrixView<block>(local.data(),nq,1));
 macoro::sync_wait(g.run(s));
 auto bytes=g.getOutputView(0);std::copy(bytes.begin(),bytes.begin()+bits.sizeBytes(),bits.data());
 return bits;
}
struct Okvs{
 Baxos b;u64 padded,threads;block columnSalt;
 Okvs(u64 n,u64 nt,block seed,block salt):padded(std::max<u64>(8,n)),threads(nt),columnSalt(salt){b.init(padded,1<<14,3,40,PaxosParam::GF128,seed);}
 u64 size(){return b.size()+1;}
 block column(block x){
  // Independent RO domain, salted after fixed inputs, separate from Baxos AES.
  const char* domain="align-okvs-independent-column-v1";oc::RandomOracle h(16);
  h.Update(domain,std::strlen(domain));h.Update(columnSalt);h.Update(x);block out;h.Final(out);return out;
 }
 Blocks encode(Blocks keys,Blocks values,PRNG& prng){
  while(keys.size()<padded){keys.push_back(prng.get());values.push_back(prng.get());}
  auto expected=values;
  // Uniform-fiber encoding on the extended map (H_x, rho(x)).
  // A deterministic right inverse is (Baxos::solve(v), 0).
  Blocks z(size());prng.get(z.data(),z.size());auto hz=decode(keys,z);
  for(u64 j=0;j<values.size();++j)values[j]=values[j]^hz[j];
  Blocks base(b.size());b.solve<block>(keys,values,base,nullptr,threads);
  Blocks d(size(),oc::ZeroBlock);std::copy(base.begin(),base.end(),d.begin());
  for(u64 j=0;j<d.size();++j)d[j]=d[j]^z[j];
  auto check=decode(keys,d);for(u64 j=0;j<check.size();++j)if(check[j]!=expected[j])throw std::runtime_error("OKVS encode correctness invariant failed");return d;
 }
 Blocks decode(Blocks& keys,Blocks& d){
  if(d.size()!=size())throw std::runtime_error("extended OKVS length mismatch");
  Blocks v(keys.size());if(keys.size())b.decode<block>(keys,v,oc::span<block>(d.data(),b.size()),threads);
  for(u64 j=0;j<keys.size();++j)v[j]=v[j]^column(keys[j]).gf128Mul(d.back());
  return v;
 }
 Blocks refresh(Blocks& keys,Blocks& d,PRNG& prng){return encode(keys,decode(keys,d),prng);}
};
