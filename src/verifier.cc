#include <array>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <charconv>
#include <sstream>
using Z=__int128_t;
constexpr int M=6, N=7, MAXD=26;
constexpr int ALL=(1<<N)-1, RES=(1<<M);
constexpr Z BASE=46656;
using Arr=std::array<int,M>;
using Mask=std::array<int,128>;
using Counts=std::array<int,28>;
struct Box { Arr d{}, k{}; int depth=0; };
struct Tally {
 Z ordinary=0, bridge=0, volume=0;
 uint64_t leaves=0, splits=0, exact=0, edges=0, residual=0;
 int maxdepth=0;
 Arr maxcoords{};
};
void require(bool v,const char* message){if(!v)throw std::runtime_error(message);}
std::string decimal(Z z){
 if(!z)return "0";
 require(z>0,"negative output");
 std::string s;for(;z;z/=10)s.push_back(char('0'+z%10));std::reverse(s.begin(),s.end());return s;
}
struct Moments { Z tab[3][3]{}; Z &at(int a,int b){return tab[a][b];} };
Moments moment(int d,int k){
 // Divide each numerator by 6n^2, averaging over [k/n,(k+1)/n].
 Z n=Z(1)<<d;
 Z l=k, r=k+1;
 Z den=6*n*n, first=3*n*(r*r-l*l), second=2*(r*r*r-l*l*l);
 Moments t;
 t.at(0,0)=den;t.at(1,0)=first;t.at(2,0)=second;
 t.at(0,1)=den-first;t.at(1,1)=first-second;t.at(0,2)=den-2*first+second;
 return t;
}
constexpr int idx(int i,int j){return i*N-i*(i-1)/2+j-i;}
std::array<Z,28> integrate_matrix(const Box &b){
 std::array<Moments,M> t{};
 for(int h=0;h<M;h++)t[h]=moment(b.d[h],b.k[h]);
 std::array<Z,28> out{};
 for(int i=0;i<N;i++)for(int j=i;j<N;j++){
  Z p=1;
  for(int h=0;h<M;h++)p*=t[h].at(int(i==h)+int(j==h),int(i>h)+int(j>h));
  out[idx(i,j)]=p;
 }
 Z whole=0;
 for(int i=0;i<N;i++)for(int j=i;j<N;j++)whole+=out[idx(i,j)]*(i==j?1:2);
 require(whole==(BASE<<(2*b.depth)),"joint moments fail sum(P)=1 identity");
 return out;
}
using Edge=std::array<int8_t,28>;
std::array<std::array<Edge,128>,128> edge;
void init_edges(){
 for(int x=0;x<=ALL;x++)for(int y=0;y<=ALL;y++)
 for(int i=0;i<N;i++)for(int j=i;j<N;j++){
  int a=((y>>i)&1)-((x>>i)&1), b=((y>>j)&1)-((x>>j)&1);
  edge[x][y][idx(i,j)]=a*b*(i==j?1:2);
 }
}
struct Line {
 std::array<char,700> buf{};
 const char* it=nullptr;
 const char* end=nullptr;
 bool get(std::istream &in) {
  if(!in.getline(buf.data(), buf.size())){
    if(in.eof() && in.gcount()==0)return false;
    throw std::runtime_error("overlong line or input error");
  }
  it=buf.data();end=it+in.gcount()-(in.eof()?0:1);
  return true;
 }
 char type(){require(it<end,"empty node");return *it++;}
 int integer(){
  require(it<end&&*it==' ',"missing token separator");
  ++it;
  require(it<end&&*it>='0'&&*it<='9',"unsigned decimal token required");
  int v=0;
  auto a=std::from_chars(it,end,v);
  require(a.ec==std::errc(),"invalid integer token");
  it=a.ptr;
  return v;
 }
 void done(){require(it==end,"unexpected suffix");}
};
void visit(std::istream& in,Line& line,const Box& cell,Tally& accum){
 require(line.get(in),"truncated partition");
 char node=line.type();
 if(node=='S'){
  int j=line.integer();line.done();
  require(j>=0&&j<M&&cell.depth<MAXD,"invalid split");
  Box child=cell;
  child.d[j]++;child.k[j]*=2;child.depth++;
  ++accum.splits;require(accum.splits<=1259079,"too many splits");
  visit(in,line,child,accum);
  ++child.k[j];
  visit(in,line,child,accum);
  return;
 }
 Z a=0,b=0;
 if(node=='E'){
  line.done();
  require(cell.depth==1 && cell.d[0]==1 && cell.k[0]==1,"unexpected exact cell geometry");
  // Integral over [1/2,1] is (1/6,1/12), conditional mean twice that.
  auto den=BASE<<2;
  a=den/3;b=den/6;
  ++accum.exact;
 }else{
  require(node=='L',"invalid leaf tag");
  const int length=line.integer();
  require(length>=2&&length<=128,"invalid path length");
  Mask path{};
  for(int i=0;i<length;i++){
   path[i]=line.integer();
   require(path[i]>=0&&path[i]<=ALL,"path vertex out of range");
  }
  line.done();require(path[0]==0&&path[length-1]==ALL,"bad path endpoints");
  const auto mat=integrate_matrix(cell);
  Counts coef{};
  int res=0;
  for(int i=1;i<length;i++){
   const int x=path[i-1],y=path[i];
   if((x^y)==RES){++res;continue;}
   const auto &weights=edge[x][y];
   for(int j=0;j<28;j++)coef[j]+=weights[j];
  }
  for(int j=0;j<28;j++)a+=coef[j]*mat[j];
  b=res*mat.back();
  accum.edges+=length-1;
  accum.residual+=res;
 }
 require(a>=0&&b>=0,"negative energy");
 // Data bounding ensures signed 128-bit: each local term <=127*BASE*2^(2*depth),
 // by sum(P)=1 and nonnegative moments. Total <=127*BASE*2^(3*MAXD).
 accum.ordinary+=a<<(3*(MAXD-cell.depth));
 accum.bridge+=b<<(3*(MAXD-cell.depth));
 accum.volume+=Z(1)<<(MAXD-cell.depth);
 ++accum.leaves;
 accum.maxdepth=std::max(accum.maxdepth,cell.depth);
 for(int j=0;j<M;j++)accum.maxcoords[j]=std::max(accum.maxcoords[j],cell.d[j]);
}
void self_test(){
 require(idx(0,0)==0&&idx(6,6)==27,"invalid matrix indexing");
 const auto u=integrate_matrix(Box{});
 // E[P0^2]=1/3, E[P0P1]=1/12, E[R6^2]=1/3^6.
 require(3*u[0]==BASE&&12*u[1]==BASE&&729*u.back()==BASE,"uniform-cell joint moment check failed");
 Box b;b.d[0]=1;b.k[0]=1;b.depth=1;
 const auto h=integrate_matrix(b);
 // E[P0^2] over [1/2,1]=7/12.
 require(h[0]*12==7*(BASE<<2),"half-cell joint moment check failed");
}
int main(int argc,char** argv){
 try{
  require(argc==1,"stdin only");
  init_edges();self_test();
  std::ios_base::sync_with_stdio(false);
  Line line;
  require(line.get(std::cin) && std::string(line.it,line.end)=="C2PATH_V2 6","wrong header");
  Tally t;
  visit(std::cin,line,Box{},t);
  require(!line.get(std::cin),"trailing data");
  require(t.volume==(Z(1)<<MAXD) && t.splits+1==t.leaves,"incomplete tiling");
  const Z D=BASE<<(3*MAXD);
  require(t.bridge<D,"B >= 1");
  // Values for this fixed archive, including strict U < 0.249.
  require(t.leaves==1259080 && t.exact==1 && t.edges==77187941 && t.residual==22185035
    && t.maxdepth==26 && t.maxcoords==Arr{10,9,8,7,7,6},"fixed certificate statistics mismatch");
  require(1000*t.ordinary<249*(D-t.bridge),"U >= 0.249");
  std::cout<<decimal(t.ordinary)<<" "<<decimal(t.bridge)<<" "<<decimal(D)<<"\n";
  return 0;
 }catch(const std::exception &e){std::cerr<<"REJECT: "<<e.what()<<"\n";return 2;}
}
