// Standalone census of positive, distinct primitive triples of r-full integers.
// No external tables. Usage: census [sum_exclusive=4000000000000000000]
//   [r=5] [pruning_prime_1=2] [pruning_prime_2=3] [listfile=-]
//   [max_summand_exclusive=sum_exclusive] [min_sum_inclusive=1].
// The term "pruning prime" is conventional: the proof works for any modulus > 1.
// With both pruning moduli 1 the search includes all pairings.
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

using U = std::uint64_t;
using I = std::uint32_t;
using Triple = std::array<U,3>;
static void check(bool b, const char* message) {
    if (!b) throw std::runtime_error(message);
}
static U input(const char* x) {
    std::string s(x);
    check(!s.empty() && s.find_first_not_of("0123456789")==std::string::npos,"bad integer");
    return std::stoull(s);
}

struct Generate {
    std::vector<U> primes, powers, all;
    U top;
    Generate(U limit, U r) : top(limit-1) {
        for (U v=2;;++v) {
            U w=1;
            for (U k=0;k<r;++k) {
                if (w>top/v) { extend(0,1); return; }
                w*=v;
            }
            bool prime=true;
            for (U p:primes) {
                if (p>v/p) break;
                if (v%p==0) {prime=false; break;}
            }
            if (prime) { primes.push_back(v); powers.push_back(w); }
        }
    }
    void extend(std::size_t next,U n) {
        all.push_back(n);
        for (std::size_t j=next;j<primes.size() && powers[j]<=top/n;++j) {
            U m=n*powers[j];
            for (;;) {
                extend(j+1,m);
                if (m>top/primes[j]) break;
                m*=primes[j];
            }
        }
    }
};

// A lossless chained sum table. The index mixer is used only for addressing.
// Comparisons always use the full unsigned sum, including duplicate sums.
struct Table {
    static constexpr unsigned bits=21;
    static constexpr I buckets=I{1}<<bits, capacity=buckets/2;
    struct Node { U sum; I idx, next; };
    std::vector<I> head;
    std::vector<Node> node;
    Table():head(buckets),node(capacity+1){}
    static I address(U n) {
        // Unsigned wraparound is intentional here only.
        return I((n*UINT64_C(11400714819323198485))>>(64-bits));
    }
    I used=0;
    void reset(){std::fill(head.begin(),head.end(),0); used=0;}
    void insert(U sum,I a) {
        I h=address(sum);
        check(used<capacity,"unexpected band overflow");
        node[++used]={sum,a,head[h]};
        head[h]=used;
    }
};

struct Search {
    struct Item {U v; I flag;};
    using Group=std::vector<U>;
    std::array<Group,4> summands, targets;
    std::vector<Item> xs;
    Table table;
    U low,hi,cap,u,v;
    U bands=0, left=0, right=0, equal=0, distinct=0, accepted=0;
    std::map<Triple,U> found;

    I mask(U n) const {
        return I(u>1 && n%u==0) + 2*I(v>1 && n%v==0);
    }
    Search(const std::vector<U>& f,U lo,U high,U cap0,U u0,U v0):
          low(lo),hi(high),cap(cap0),u(u0),v(v0) {
        for (U n:f) {
            I flag=mask(n);
            if (n<cap) xs.push_back({n,flag});
            for(I m=0;m<4;++m) if ((m&flag)==0) {
                if(n<cap) summands[m].push_back(n);
                if(n>=low) targets[m].push_back(n);
            }
        }
        check(xs.size()<std::numeric_limits<I>::max(),"too many summands");
    }

    // a strictly increases. The first b with a+b >= lo (and similarly hi)
    // can only move to the left. The first b>a can only move to the right.
    // Avoid even the addition until the sum is known to be less than hi.
    template<bool store> U rows(U lo,U high) {
        std::array<std::size_t,4> l{},h{},strict{};
        for(I m=0;m<4;++m) l[m]=h[m]=summands[m].size();
        U count=0;
        for(I i=0;i<xs.size();++i) {
            const auto [a,m]=xs[i];
            if (a>=high || a>=high-a) break;
            auto& w=summands[m];
            const U lower=lo>a?lo-a:0, upper=high-a;
            while(l[m] && w[l[m]-1]>=lower) --l[m];
            while(h[m] && w[h[m]-1]>=upper) --h[m];
            while(strict[m]<w.size() && w[strict[m]]<=a) ++strict[m];
            auto first=std::max(l[m],strict[m]);
            if (first>=h[m]) continue;
            count+=h[m]-first;
            if constexpr(store) {
                for (auto k=first;k<h[m];++k) table.insert(a+w[k],i);
            } else if(count>Table::capacity) return count;
        }
        return count;
    }

    void probe(U lo,U high) {
        // Both d cutoffs for each c are monotone in c. We use subtraction
        // after checking d>c so that a large c+high never overflows.
        std::array<std::size_t,4> l{},h{};
        for (const auto& t:xs) {
            const auto [c,m]=t;
            const auto& w=targets[m];
            if(w.empty() || w.back()<=c || w.back()-c<lo) continue;
            while(l[m]<w.size() && (w[l[m]]<=c || w[l[m]]-c<lo)) ++l[m];
            h[m]=std::max(l[m],h[m]);
            while(h[m]<w.size() && w[h[m]]-c<high) ++h[m];
            right+=h[m]-l[m];
            for (auto k=l[m];k<h[m];++k) {
                const U d=w[k], s=d-c;
                for (I j=table.head[Table::address(s)];j;j=table.node[j].next) {
                    const auto& e=table.node[j];
                    if(e.sum!=s) continue;
                    ++equal;
                    const U a=xs[e.idx].v,b=s-a;
                    if(c==a || c==b) continue;
                    ++distinct;
                    if(std::gcd(std::gcd(a,b),c)!=1) continue;
                    ++accepted;
                    Triple z{a,b,c};
                    std::sort(z.begin(),z.end());
                    check(z[0]<z[1] && z[1]<z[2] && z[2]<cap && d>=low &&
                          d<hi && a+b+c==d,"invalid triple");
                    ++found[z];
                }
            }
        }
    }

    void band(U lo,U high) {
        U cnt=rows<false>(lo,high);
        if (!cnt) return;
        if(cnt>Table::capacity) {
            U mid=lo+(high-lo)/2;
            check(mid>lo,"too many identical sums");
            band(lo,mid); band(mid,high);
            return;
        }
        table.reset();
        check(rows<true>(lo,high)==cnt && table.used==cnt,"bad band");
        ++bands; left+=cnt;
        probe(lo,high);
        if (bands%256==0) std::cerr<<"bands "<<bands<<" through "<<high<<'\n';
    }
    void go() {
        band(1,hi);
        for(const auto& [z,multiplicity]:found){
            U d=z[0]+z[1]+z[2];
            U expected=0;
            for (int i=0;i<3;++i) {
                if (!(mask(z[i])&mask(d)) &&
                    !(mask(z[(i+1)%3])&mask(z[(i+2)%3]))) ++expected;
            }
            check(multiplicity==expected && expected>=1 && expected<=3,"pairing check");
            std::cout<<"hit "<<z[0]<<' '<<z[1]<<' '<<z[2]<<' '<<d<<' '<<multiplicity<<'\n';
        }
        std::cout<<"bands "<<bands<<" pairs "<<left<<" differences_probed "<<right
                 <<" equalities "<<equal<<" distinct "<<distinct<<" primitive "<<accepted
                 <<" unique "<<found.size()<<'\n';
    }
};

int main(int argc,char** argv) try {
    auto begin=std::chrono::steady_clock::now();
    check(argc<=8,"unexpected arguments");
    const U hi=argc>1?input(argv[1]):UINT64_C(4000000000000000000);
    const U r=argc>2?input(argv[2]):5, u=argc>3?input(argv[3]):2,v=argc>4?input(argv[4]):3;
    const U cap=argc>6?input(argv[6]):hi, low=argc>7?input(argv[7]):1;
    check(hi>1 && r>=2 && r<=64 && low>0 && low<hi && cap>1 && cap<=hi,"range");
    check((r>2 || hi<=100000000) && (r>3 || hi<=UINT64_C(1000000000000000)),"test bound");
    Generate list(hi,r);
    auto& f=list.all;
    std::sort(f.begin(),f.end());
    check(std::adjacent_find(f.begin(),f.end())==f.end(),"duplicate");
    check(f.front()==1 && f.back()<hi,"generation range");
    std::cout<<"range "<<low<<' '<<hi<<" cap "<<cap<<" r "<<r<<" filters "<<u<<' '<<v<<'\n';
    std::cout<<"full "<<f.size()<<" primes "<<list.primes.size()<<" largest "<<f.back()<<std::endl;
    if(argc>5 && std::string(argv[5])!="-") {
        std::ofstream out(argv[5]);
        for(auto n:f) out<<n<<'\n';
        out.close(); check(out.good(),"list write");
    }
    Search s(f,low,hi,cap,u,v);
    s.go();
    std::cout<<"seconds "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count()<<'\n';
    return 0;
} catch(const std::exception& e) {std::cerr<<"failure: "<<e.what()<<'\n';return 1;}
