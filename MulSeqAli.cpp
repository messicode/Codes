#include <bits/stdc++.h>
#include <windows.h>
#include <psapi.h>
#include <string>
using namespace std;

static int S[5][5];

// We'll store the sequences + lengths globally
static string A, B, C;
static int m, n, k; // lengths of A,B,C

static SIZE_T peakMemoryUsage = 0;

static inline int charToIndex(char c) {
    // Switch replaced with if-ladder for speed
    // or you can keep a small lookup table, e.g.:
    //   static const int map[256] = {...};
    //   return map[(unsigned char)c];
    // But here's a direct approach:
    if(c=='A') return 0;
    else if(c=='C') return 1;
    else if(c=='G') return 2;
    else if(c=='T') return 3;
    return 4; // gap or unknown
}

// Inline tripleScore
static inline int tripleScore(int x, int y, int z) {
    // We sum all pairwise: S[x][y] + S[x][z] + S[y][z].
    // Inlined for speed, so no function call overhead.
    return S[x][y] + S[x][z] + S[y][z];
}

// --------------------------------------------------------------------
// Function to get the current memory usage of the process
// We'll call this occasionally, not in the tightest loop.
static SIZE_T getProcessMemoryUsage() {
    PROCESS_MEMORY_COUNTERS_EX pmc;
    GetProcessMemoryInfo(GetCurrentProcess(),
                         (PROCESS_MEMORY_COUNTERS*)&pmc,
                         sizeof(pmc));
    return pmc.WorkingSetSize;  // physical memory used by the process
}

// We'll define a struct to hold the final alignment
struct TripleAlign {
    string A_aln;
    string B_aln;
    string C_aln;
};

#define IDX_2D(iOff, jOff, bLenPlus1) ((iOff) * (bLenPlus1) + (jOff))

// We only use 3D indexing in our direct fallback. For partial expansions
// we only store 2D slices, so let's define an inline / macro:
static inline int idx3D(int x, int y, int z, int bLenPlus1, int cLenPlus1) {
    // (x*(bLen+1) + y)*(cLen+1) + z
    return ((x * bLenPlus1) + y) * cLenPlus1 + z;
}

static TripleAlign direct3DAlignFull(int iStart,int iEnd,
                                     int jStart,int jEnd,
                                     int kStart,int kEnd)
{
    const int aLen = iEnd - iStart;
    const int bLen = jEnd - jStart;
    const int cLen = kEnd - kStart;

    // We'll make local copies of the subranges to avoid repeatedly calling substr
    // (though substr isn't that expensive, this can help a bit).
    vector<int> Aind(aLen), Bind(bLen), Cind(cLen);
    for(int i=0; i<aLen; i++){
        Aind[i] = charToIndex(A[iStart + i]);
    }
    for(int j=0; j<bLen; j++){
        Bind[j] = charToIndex(B[jStart + j]);
    }
    for(int z=0; z<cLen; z++){
        Cind[z] = charToIndex(C[kStart + z]);
    }

    // create the 3D DP array
    const int bLenP1 = (bLen+1), cLenP1 = (cLen+1);
    vector<int> dp((aLen+1)*bLenP1*cLenP1, 0);

    // We'll do boundary initialization for global alignment
    // dp(0,0,0)=0, fill i=0..aLen, j=0..bLen, z=0..cLen

    // fill dp(0, y,z)
    for(int y=1; y<=bLen; y++){
        const int bIdx = Bind[y-1];
        const int prevVal = dp[idx3D(0, y-1, 0, bLenP1, cLenP1)];
        dp[idx3D(0, y, 0, bLenP1, cLenP1)] = prevVal + tripleScore(4, bIdx, 4);
    }
    for(int z=1; z<=cLen; z++){
        const int cIdx = Cind[z-1];
        const int prevVal = dp[idx3D(0, 0, z-1, bLenP1, cLenP1)];
        dp[idx3D(0, 0, z, bLenP1, cLenP1)] = prevVal + tripleScore(4,4,cIdx);
    }
    // fill dp(0,y,z) with y>0,z>0
    for(int y=1; y<=bLen; y++){
        for(int z_=1; z_<=cLen; z_++){
            const int bIdx = Bind[y-1];
            const int cIdx = Cind[z_-1];
            const int s1 = dp[idx3D(0, y-1, z_, bLenP1, cLenP1)]
                           + tripleScore(4, bIdx, 4);
            const int s2 = dp[idx3D(0, y, z_-1, bLenP1, cLenP1)]
                           + tripleScore(4,4,cIdx);
            const int s3 = dp[idx3D(0, y-1, z_-1, bLenP1, cLenP1)]
                           + tripleScore(4, bIdx, cIdx);

            // manual chain-of-if for max of 3
            int best = s1;
            if(s2>best) best=s2;
            if(s3>best) best=s3;
            dp[idx3D(0, y, z_, bLenP1, cLenP1)] = best;
        }
    }

    // fill for x=1..aLen
    for(int x=1; x<=aLen; x++){
        const int aIdx = Aind[x-1];
        // fill dp(x,0,0)
        {
            const int prevVal = dp[idx3D(x-1, 0, 0, bLenP1, cLenP1)];
            dp[idx3D(x, 0, 0, bLenP1, cLenP1)] = prevVal + tripleScore(aIdx,4,4);
        }
        // fill dp(x,0,z)
        for(int z_=1; z_<=cLen; z_++){
            const int cIdx = Cind[z_-1];
            const int cand = dp[idx3D(x, 0, z_-1, bLenP1, cLenP1)]
                             + tripleScore(aIdx,4,cIdx);
            dp[idx3D(x, 0, z_, bLenP1, cLenP1)] = cand;
        }
        // fill dp(x,y,0)
        for(int y=1; y<=bLen; y++){
            const int bIdx = Bind[y-1];
            const int cand = dp[idx3D(x, y-1, 0, bLenP1, cLenP1)]
                             + tripleScore(aIdx,bIdx,4);
            dp[idx3D(x, y, 0, bLenP1, cLenP1)] = cand;
        }
        // fill dp(x,y,z)
        for(int y=1; y<=bLen; y++){
            const int bIdx = Bind[y-1];
            for(int z_=1; z_<=cLen; z_++){
                const int cIdx = Cind[z_-1];

                // we have 7 possible transitions:
                const int val1 = dp[idx3D(x-1,y,  z_, bLenP1,cLenP1)]
                                 + tripleScore(aIdx, 4, 4);
                const int val2 = dp[idx3D(x,  y-1,z_, bLenP1,cLenP1)]
                                 + tripleScore(4, bIdx, 4);
                const int val3 = dp[idx3D(x,  y,  z_-1,bLenP1,cLenP1)]
                                 + tripleScore(4, 4, cIdx);
                const int val4 = dp[idx3D(x-1,y-1,z_, bLenP1,cLenP1)]
                                 + tripleScore(aIdx,bIdx,4);
                const int val5 = dp[idx3D(x-1,y,z_-1,bLenP1,cLenP1)]
                                 + tripleScore(aIdx,4,cIdx);
                const int val6 = dp[idx3D(x,  y-1,z_-1,bLenP1,cLenP1)]
                                 + tripleScore(4,bIdx,cIdx);
                const int val7 = dp[idx3D(x-1,y-1,z_-1,bLenP1,cLenP1)]
                                 + tripleScore(aIdx,bIdx,cIdx);

                // chain-of-if for max of 7
                int best = val1;
                if(val2>best) best=val2;
                if(val3>best) best=val3;
                if(val4>best) best=val4;
                if(val5>best) best=val5;
                if(val6>best) best=val6;
                if(val7>best) best=val7;

                dp[idx3D(x,y,z_,bLenP1,cLenP1)] = best;
            }
        }
    }

    // measure memory usage occasionally
    {
        SIZE_T currentMemUsage = getProcessMemoryUsage();
        if(currentMemUsage > peakMemoryUsage){
            peakMemoryUsage = currentMemUsage;
        }
    }

    // backtrack
    TripleAlign res;
    {
        int x_ = aLen, y_ = bLen, z_ = cLen;
        string revA, revB, revC;
        revA.reserve(aLen+bLen+cLen); // reserve maximum possible length
        revB.reserve(aLen+bLen+cLen);
        revC.reserve(aLen+bLen+cLen);

        while(x_>0 || y_>0 || z_>0){
            const int cur = dp[idx3D(x_, y_, z_, bLenP1, cLenP1)];
            const int aIdx = (x_>0)? Aind[x_-1]: 4;
            const int bIdx = (y_>0)? Bind[y_-1]: 4;
            const int cIdx = (z_>0)? Cind[z_-1]: 4;

            // We'll check the same 7 transitions in reverse:
            // (7) x-1,y-1,z-1
            if(x_>0 && y_>0 && z_>0){
                int cand = dp[idx3D(x_-1,y_-1,z_-1,bLenP1,cLenP1)]
                           + tripleScore(aIdx,bIdx,cIdx);
                if(cand==cur){
                    revA.push_back((char) "ACGT-"[aIdx]);
                    revB.push_back((char) "ACGT-"[bIdx]);
                    revC.push_back((char) "ACGT-"[cIdx]);
                    x_--;y_--;z_--;
                    continue;
                }
            }
            // (1) x-1,y,z
            if(x_>0){
                int cand = dp[idx3D(x_-1,y_,z_,bLenP1,cLenP1)]
                           + tripleScore(aIdx,4,4);
                if(cand==cur){
                    revA.push_back((char) "ACGT-"[aIdx]);
                    revB.push_back('-');
                    revC.push_back('-');
                    x_--;
                    continue;
                }
            }
            // (2) x,y-1,z
            if(y_>0){
                int cand = dp[idx3D(x_,y_-1,z_,bLenP1,cLenP1)]
                           + tripleScore(4,bIdx,4);
                if(cand==cur){
                    revA.push_back('-');
                    revB.push_back((char) "ACGT-"[bIdx]);
                    revC.push_back('-');
                    y_--;
                    continue;
                }
            }
            // (3) x,y,z-1
            if(z_>0){
                int cand = dp[idx3D(x_,y_,z_-1,bLenP1,cLenP1)]
                           + tripleScore(4,4,cIdx);
                if(cand==cur){
                    revA.push_back('-');
                    revB.push_back('-');
                    revC.push_back((char) "ACGT-"[cIdx]);
                    z_--;
                    continue;
                }
            }
            // (4) x-1,y-1,z
            if(x_>0 && y_>0){
                int cand = dp[idx3D(x_-1,y_-1,z_,bLenP1,cLenP1)]
                           + tripleScore(aIdx,bIdx,4);
                if(cand==cur){
                    revA.push_back((char) "ACGT-"[aIdx]);
                    revB.push_back((char) "ACGT-"[bIdx]);
                    revC.push_back('-');
                    x_--;y_--;
                    continue;
                }
            }
            // (5) x-1,y,z-1
            if(x_>0 && z_>0){
                int cand = dp[idx3D(x_-1,y_,z_-1,bLenP1,cLenP1)]
                           + tripleScore(aIdx,4,cIdx);
                if(cand==cur){
                    revA.push_back((char) "ACGT-"[aIdx]);
                    revB.push_back('-');
                    revC.push_back((char) "ACGT-"[cIdx]);
                    x_--;z_--;
                    continue;
                }
            }
            // (6) x,y-1,z-1
            if(y_>0 && z_>0){
                int cand = dp[idx3D(x_,y_-1,z_-1,bLenP1,cLenP1)]
                           + tripleScore(4,bIdx,cIdx);
                if(cand==cur){
                    revA.push_back('-');
                    revB.push_back((char) "ACGT-"[bIdx]);
                    revC.push_back((char) "ACGT-"[cIdx]);
                    y_--;z_--;
                    continue;
                }
            }
            // if none matched, break
            break;
        }
        reverse(revA.begin(), revA.end());
        reverse(revB.begin(), revB.end());
        reverse(revC.begin(), revC.end());

        res.A_aln = std::move(revA);
        res.B_aln = std::move(revB);
        res.C_aln = std::move(revC);
    }

    return res;
}

static vector<int> forwardSlice3D(int iStart,int iEnd,
                                  int jStart,int jEnd,
                                  int kStart,int kMid)
{
    const int aLen = (iEnd - iStart);
    const int bLen = (jEnd - jStart);
    const int cSteps = (kMid - kStart);

    // Prepare local arrays for A,B to avoid repeated charToIndex calls
    vector<int> Aind(aLen), Bind(bLen);
    for(int i=0; i<aLen; i++){
        Aind[i] = charToIndex(A[iStart + i]);
    }
    for(int j=0; j<bLen; j++){
        Bind[j] = charToIndex(B[jStart + j]);
    }

    // We'll store dp in 2D arrays: prev and curr
    vector<int> prev((aLen+1)*(bLen+1)), curr((aLen+1)*(bLen+1));

    // Helper lambdas for get/set
    auto getDP = [&](const vector<int> &v, int i_, int j_){
        return v[IDX_2D(i_, j_, bLen+1)];
    };
    auto setDP = [&](vector<int> &v, int i_, int j_, int val){
        v[IDX_2D(i_, j_, bLen+1)] = val;
    };

    // At k=kStart => we treat dimension c as if it's all gaps
    // Initialize dp(0..aLen, 0..bLen)
    // dp(0,0)=0
    setDP(prev, 0, 0, 0);
    // fill i>0, j=0
    for(int iOff=1; iOff<=aLen; iOff++){
        int aIdx = Aind[iOff-1];
        int oldVal = getDP(prev, iOff-1, 0);
        setDP(prev, iOff, 0, oldVal + tripleScore(aIdx,4,4));
    }
    // fill i=0, j>0
    for(int jOff=1; jOff<=bLen; jOff++){
        int bIdx = Bind[jOff-1];
        int oldVal = getDP(prev, 0, jOff-1);
        setDP(prev, 0, jOff, oldVal + tripleScore(4,bIdx,4));
    }
    // fill interior
    for(int iOff=1; iOff<=aLen; iOff++){
        int aIdx = Aind[iOff-1];
        for(int jOff=1; jOff<=bLen; jOff++){
            int bIdx = Bind[jOff-1];
            int val1 = getDP(prev, iOff-1, jOff)   + tripleScore(aIdx,4,4);
            int val2 = getDP(prev, iOff,   jOff-1) + tripleScore(4,bIdx,4);
            int val3 = getDP(prev, iOff-1, jOff-1) + tripleScore(aIdx,bIdx,4);

            // manual max of 3
            int best = val1;
            if(val2>best) best=val2;
            if(val3>best) best=val3;
            setDP(prev, iOff, jOff, best);
        }
    }

    // Now proceed from kStart+1..kMid
    for(int step=1; step<=cSteps; step++){
        int cPos = kStart + (step-1);
        int cIdx = charToIndex(C[cPos]);
        // reset curr
        std::fill(curr.begin(), curr.end(), 0);

        // dp(0,0): from prev(0,0) + tripleScore('-', '-', c)
        {
            int oldVal = getDP(prev,0,0);
            setDP(curr,0,0, oldVal + tripleScore(4,4,cIdx));
        }

        // fill i>0, j=0
        for(int iOff=1; iOff<=aLen; iOff++){
            int aIdx = Aind[iOff-1];
            // transitions:
            // (1) from dp(curr,iOff-1,0) + tripleScore(aIdx,'-','-')
            int val1 = getDP(curr, iOff-1, 0) + tripleScore(aIdx,4,4);
            // (2) from dp(prev,iOff,0)    + tripleScore('-','-', cIdx)
            int val2 = getDP(prev, iOff,   0) + tripleScore(4,4,cIdx);
            // (3) from dp(prev,iOff-1,0)  + tripleScore(aIdx,'-', cIdx)
            int val3 = getDP(prev, iOff-1,0)  + tripleScore(aIdx,4,cIdx);

            int best = val1;
            if(val2>best) best=val2;
            if(val3>best) best=val3;
            setDP(curr,iOff,0,best);
        }
        // fill i=0, j>0
        for(int jOff=1; jOff<=bLen; jOff++){
            int bIdx = Bind[jOff-1];
            int val1 = getDP(curr, 0, jOff-1) + tripleScore(4,bIdx,4);
            int val2 = getDP(prev, 0, jOff)   + tripleScore(4,4,cIdx);
            int val3 = getDP(prev, 0, jOff-1) + tripleScore(4,bIdx,cIdx);

            int best = val1;
            if(val2>best) best=val2;
            if(val3>best) best=val3;
            setDP(curr, 0, jOff, best);
        }
        // fill interior
        for(int iOff=1; iOff<=aLen; iOff++){
            int aIdx = Aind[iOff-1];
            for(int jOff=1; jOff<=bLen; jOff++){
                int bIdx = Bind[jOff-1];
                // 7 possible transitions in partial expansions
                int val1 = getDP(prev, iOff,   jOff)   + tripleScore(4,4,cIdx);
                int val2 = getDP(curr, iOff-1, jOff)   + tripleScore(aIdx,4,4);
                int val3 = getDP(curr, iOff,   jOff-1) + tripleScore(4,bIdx,4);
                int val4 = getDP(prev, iOff-1, jOff)   + tripleScore(aIdx,4,cIdx);
                int val5 = getDP(prev, iOff,   jOff-1) + tripleScore(4,bIdx,cIdx);
                int val6 = getDP(curr, iOff-1, jOff-1) + tripleScore(aIdx,bIdx,4);
                int val7 = getDP(prev, iOff-1, jOff-1) + tripleScore(aIdx,bIdx,cIdx);

                int best = val1;
                if(val2>best) best=val2;
                if(val3>best) best=val3;
                if(val4>best) best=val4;
                if(val5>best) best=val5;
                if(val6>best) best=val6;
                if(val7>best) best=val7;
                setDP(curr, iOff, jOff, best);
            }
        }
        prev.swap(curr);
    }

    return prev; // DP array for plane kMid
}

static vector<int> backwardSlice3D(int iStart,int iEnd,
                                   int jStart,int jEnd,
                                   int kMid,int kEnd)
{
    // Similar approach in reverse from kEnd..kMid
    const int aLen = (iEnd - iStart);
    const int bLen = (jEnd - jStart);
    const int cSteps = (kEnd - kMid);

    // local arrays
    vector<int> Aind(aLen), Bind(bLen);
    for(int i=0; i<aLen; i++){
        Aind[i] = charToIndex(A[iStart + i]);
    }
    for(int j=0; j<bLen; j++){
        Bind[j] = charToIndex(B[jStart + j]);
    }

    vector<int> prev((aLen+1)*(bLen+1)), curr((aLen+1)*(bLen+1));

    auto getDP = [&](const vector<int> &v, int i_, int j_){
        return v[IDX_2D(i_, j_, bLen+1)];
    };
    auto setDP = [&](vector<int> &v, int i_, int j_, int val){
        v[IDX_2D(i_, j_, bLen+1)] = val;
    };

    // initialization at kEnd => dp(aLen,bLen)=0
    // fill boundaries in reverse
    // dp(aLen,bLen)=0
    setDP(prev,aLen,bLen,0);

    // fill row aLen, col from bLen-1..0
    for(int jOff=bLen-1; jOff>=0; jOff--){
        int bIdx = Bind[jOff];
        int val = getDP(prev,aLen,jOff+1) + tripleScore(4,bIdx,4);
        setDP(prev,aLen,jOff,val);
    }
    // fill col bLen, row from aLen-1..0
    for(int iOff=aLen-1; iOff>=0; iOff--){
        int aIdx = Aind[iOff];
        int val = getDP(prev,iOff+1,bLen) + tripleScore(aIdx,4,4);
        setDP(prev,iOff,bLen,val);
    }
    // fill interior
    for(int iOff=aLen-1; iOff>=0; iOff--){
        int aIdx = Aind[iOff];
        for(int jOff=bLen-1; jOff>=0; jOff--){
            int bIdx = Bind[jOff];
            int val1 = getDP(prev,iOff,   jOff+1) + tripleScore(4,bIdx,4);
            int val2 = getDP(prev,iOff+1, jOff)   + tripleScore(aIdx,4,4);
            int val3 = getDP(prev,iOff+1, jOff+1) + tripleScore(aIdx,bIdx,4);

            int best = val1;
            if(val2>best) best=val2;
            if(val3>best) best=val3;
            setDP(prev,iOff,jOff,best);
        }
    }

    // now proceed kEnd-1..kMid in reverse
    for(int step=1; step<=cSteps; step++){
        int cPos = kEnd - step;
        int cIdx = charToIndex(C[cPos]);
        std::fill(curr.begin(),curr.end(),0);

        // dp(aLen,bLen) => from prev(aLen,bLen)+ tripleScore('-','-',c)
        {
            int oldVal = getDP(prev,aLen,bLen);
            setDP(curr,aLen,bLen, oldVal + tripleScore(4,4,cIdx));
        }
        // fill row aLen, jOff from bLen-1..0
        for(int jOff=bLen-1; jOff>=0; jOff--){
            int bIdx = Bind[jOff];
            int val1 = getDP(curr,aLen,jOff+1)   + tripleScore(4,bIdx,4);
            int val2 = getDP(prev,aLen,jOff)     + tripleScore(4,4,cIdx);
            int val3 = getDP(prev,aLen,jOff+1)   + tripleScore(4,bIdx,cIdx);
            int best = val1;
            if(val2>best) best=val2;
            if(val3>best) best=val3;
            setDP(curr,aLen,jOff,best);
        }
        // fill col bLen, iOff from aLen-1..0
        for(int iOff=aLen-1; iOff>=0; iOff--){
            int aIdx = Aind[iOff];
            int val1 = getDP(curr,iOff+1,bLen) + tripleScore(aIdx,4,4);
            int val2 = getDP(prev,iOff,bLen)   + tripleScore(4,4,cIdx);
            int val3 = getDP(prev,iOff+1,bLen) + tripleScore(aIdx,4,cIdx);
            int best = val1;
            if(val2>best) best=val2;
            if(val3>best) best=val3;
            setDP(curr,iOff,bLen,best);
        }
        // fill interior
        for(int iOff=aLen-1; iOff>=0; iOff--){
            int aIdx = Aind[iOff];
            for(int jOff=bLen-1; jOff>=0; jOff--){
                int bIdx = Bind[jOff];
                int val1 = getDP(prev,iOff,  jOff)   + tripleScore(4,4,cIdx);
                int val2 = getDP(curr,iOff+1,jOff)   + tripleScore(aIdx,4,4);
                int val3 = getDP(curr,iOff,  jOff+1) + tripleScore(4,bIdx,4);
                int val4 = getDP(prev,iOff+1,jOff)   + tripleScore(aIdx,4,cIdx);
                int val5 = getDP(prev,iOff,  jOff+1) + tripleScore(4,bIdx,cIdx);
                int val6 = getDP(curr,iOff+1,jOff+1) + tripleScore(aIdx,bIdx,4);
                int val7 = getDP(prev,iOff+1,jOff+1) + tripleScore(aIdx,bIdx,cIdx);

                int best = val1;
                if(val2>best) best=val2;
                if(val3>best) best=val3;
                if(val4>best) best=val4;
                if(val5>best) best=val5;
                if(val6>best) best=val6;
                if(val7>best) best=val7;
                setDP(curr,iOff,jOff,best);
            }
        }
        prev.swap(curr);
    }

    return prev;
}

// --------------------------------------------------------------------
//  Recursive align3D with Hirschberg approach in k dimension
//  (no heuristics, still O(m*n*k) time but O(m*n) space).
// --------------------------------------------------------------------
static TripleAlign align3D(int iStart,int iEnd,
                           int jStart,int jEnd,
                           int kStart,int kEnd)
{
    const int aLen = iEnd - iStart;
    const int bLen = jEnd - jStart;
    const int cLen = kEnd - kStart;

    // base case if any dimension=0 => fill with gaps
    if(aLen==0 || bLen==0 || cLen==0){
        TripleAlign out;
        const int L = max({aLen,bLen,cLen});
        int ia=0, ib=0, ic=0;
        out.A_aln.reserve(L);
        out.B_aln.reserve(L);
        out.C_aln.reserve(L);
        while(ia<aLen || ib<bLen || ic<cLen){
            char ca = (ia<aLen)? A[iStart+ia]:'-';
            char cb = (ib<bLen)? B[jStart+ib]:'-';
            char cc = (ic<cLen)? C[kStart+ic]:'-';
            out.A_aln.push_back(ca);
            out.B_aln.push_back(cb);
            out.C_aln.push_back(cc);
            if(ia<aLen) ia++;
            if(ib<bLen) ib++;
            if(ic<cLen) ic++;
        }
        return out;
    }
    // small fallback
    if(aLen<=1 || bLen<=1 || cLen<=1){
        return direct3DAlignFull(iStart,iEnd, jStart,jEnd, kStart,kEnd);
    }

    // Hirschberg in k dimension
    const int kMid = (kStart + kEnd)/2;

    // (1) forward partial expansions up to kMid
    vector<int> fwd = forwardSlice3D(iStart,iEnd, jStart,jEnd, kStart,kMid);

    // (2) backward partial expansions from kEnd down to kMid
    vector<int> bwd = backwardSlice3D(iStart,iEnd, jStart,jEnd, kMid,kEnd);

    // (3) find best crossing (i*, j*) on plane kMid
    const int aLenAll = aLen;
    const int bLenAll = bLen;

    int bestVal = INT_MIN;
    int bestI   = 0;
    int bestJ   = 0;

    auto get2D = [&](const vector<int> &v, int iOff, int jOff){
        return v[IDX_2D(iOff, jOff, bLenAll+1)];
    };
    for(int iOff=0; iOff<=aLenAll; iOff++){
        for(int jOff=0; jOff<=bLenAll; jOff++){
            int val = get2D(fwd,iOff,jOff) + get2D(bwd,iOff,jOff);
            if(val>bestVal){
                bestVal = val;
                bestI   = iOff;
                bestJ   = jOff;
            }
        }
    }

    const int crossI = iStart + bestI;
    const int crossJ = jStart + bestJ;
    const int crossK = kMid;

    // (4) recurse left block
    TripleAlign leftAln = align3D(iStart,crossI, jStart,crossJ, kStart,crossK);

    // (5) recurse right block
    TripleAlign rightAln= align3D(crossI,iEnd, crossJ,jEnd, crossK,kEnd);

    // (6) combine
    TripleAlign out;
    out.A_aln = leftAln.A_aln + rightAln.A_aln;
    out.B_aln = leftAln.B_aln + rightAln.B_aln;
    out.C_aln = leftAln.C_aln + rightAln.C_aln;

    return out;
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    using namespace std::chrono;
    auto startTime = high_resolution_clock::now();

    // read input
    cin >> m >> n >> k;
    cin >> A >> B >> C;
    for(int i=0; i<5; i++){
        for(int j=0; j<5; j++){
            cin >> S[i][j];
        }
    }

    // run alignment
    TripleAlign ans = align3D(0,m, 0,n, 0,k);

    // measure end time
    auto endTime = high_resolution_clock::now();
    double elapsedSec = duration<double>(endTime - startTime).count();

    // 1) alignment length
    int alnLen = (int)ans.A_aln.size();
    // 2) compute total alignment score
    long long totalScore=0;
    // 3) # perfect triple match
    int perfectCols=0;

    for(int i=0; i<alnLen; i++){
        int x = charToIndex(ans.A_aln[i]);
        int y = charToIndex(ans.B_aln[i]);
        int z = charToIndex(ans.C_aln[i]);
        totalScore += tripleScore(x,y,z);

        if(ans.A_aln[i] != '-'
           && ans.A_aln[i]==ans.B_aln[i]
           && ans.B_aln[i]==ans.C_aln[i])
        {
            perfectCols++;
        }
    }

    // measure memory usage once more
    {
        SIZE_T currentMemUsage = getProcessMemoryUsage();
        if(currentMemUsage > peakMemoryUsage){
            peakMemoryUsage = currentMemUsage;
        }
    }

    // output results
    cout << "Optimal Alignment Score: " << totalScore << "\n";
    cout << "Alignment Length: " << alnLen << "\n";
    cout << "Perfect Triple Matches: " << perfectCols << "\n";
    cout << fixed << setprecision(3)
         << "Running Time (s): " << elapsedSec << " sec\n"
         << "Peak Memory Usage: "
         << (peakMemoryUsage/(1024.0*1024.0)) << " MB\n";

    return 0;
}




/*

Input 0:
3 3 3
ACA
ACC
AAC
5 -4 -4 -4 -8
-4 5 -4 -4 -8
-4 -4 5 -4 -8
-4 -4 -4 5 -8
-8 -8 -8 -8 0


Input 1:

557 569 577
ACATTCTCCTTCTTATAGACTCAGGAAGCAATCATGGTGCTCTCTGCAGATGACAAAACCAACATCAAGAACTGCTGGGGGAAGATTGGTGGCCATGGTGGTGAATATGGCGAGGAGGCCCTACAGAGGATGTTCGCTGCCTTCCCCACCACCAAGACCTACTTCTCTCACATTGATGTAAGCCCCGGCTCTGCCCAGGTCAAGGCTCACGGCAAGAAGGTTGCTGATGCCTTGGCCAAAGCTGCAGACCACGTCGAAGACCTGCCTGGTGCCCTGTCCACTCTGAGCGACCTGCATGCCCACAAACTGCGTGTGGATCCTGTCAACTTCAAGTTCCTGAGCCACTGCCTGCTGGTGACCTTGGCTTGCCACCACCCTGGAGATTTCACACCCGCCATGCACGCCTCTCTGGACAAATTCCTTGCCTCTGTGAGCACTGTGCTGACCTCCAAGTACCGTTAAGCCGCCTCCTGCCGGGCTTGCCTTCTGACCAGGCCCTTCTTCCCTCCCTTGCACCTATACCTCTTGGTCTTTGAATAAAGCCTGAGTAGGAAGCA
GACACTTCTGATTCTGACAGACTCAGGAAGAAACCATGGTGCTCTCTGGGGAAGACAAAAGCAACATCAAGGCTGCCTGGGGGAAGATTGGTGGCCATGGTGCTGAATATGGAGCTGAAGCCCTGGAAAGGATGTTTGCTAGCTTCCCCACCACCAAGACCTACTTCCCTCACTTTGATGTAAGCCACGGCTCTGCCCAGGTCAAGGGTCACGGCAAGAAGGTCGCCGATGCTCTGGCCAATGCTGCAGGCCACCTCGATGACCTGCCCGGTGCCCTGTCTGCTCTGAGCGACCTGCATGCCCACAAGCTGCGTGTGGATCCCGTCAACTTCAAGCTCCTGAGCCACTGCCTGCTGGTGACCTTGGCTAGCCACCACCCTGCCGATTTCACCCCCGCGGTGCATGCCTCTCTGGACAAATTCCTTGCCTCTGTGAGCACCGTGCTGACCTCCAAGTACCGTTAAGCTGCCTTCTGCGGGGCTTGCCTTCTGGCCATGCCCTTCTTCTCTCCCTTGCACCTGTACCTCTTGGTCTTTGAATAAAGCCTGAGTAGGAAGAAAAAAAAAAAA
ACTCTTCTGGTCCCCACAGACTCAGAGAGAACCCACCATGGTGCTGTCTCCTGCCGACAAGACCAACGTCAAGGCCGCCTGGGGTAAGGTCGGCGCGCACGCTGGCGAGTATGGTGCGGAGGCCCTGGAGAGGATGTTCCTGTCCTTCCCCACCACCAAGACCTACTTCCCGCACTTCGACCTGAGCCACGGCTCTGCCCAGGTTAAGGGCCACGGCAAGAAGGTGGCCGACGCGCTGACCAACGCCGTGGCGCACGTGGACGACATGCCCAACGCGCTGTCCGCCCTGAGCGACCTGCACGCGCACAAGCTTCGGGTGGACCCGGTCAACTTCAAGCTCCTAAGCCACTGCCTGCTGGTGACCCTGGCCGCCCACCTCCCCGCCGAGTTCACCCCTGCGGTGCACGCCTCCCTGGACAAGTTCCTGGCTTCTGTGAGCACCGTGCTGACCTCCAAATACCGTTAAGCTGGAGCCTCGGTGGCCATGCTTCTTGCCCCTTGGGCCTCCCCCCAGCCCCTCCTCCCCTTCCTGCACCCGTACCCCCGTGGTCTTTGAATAAAGTCTGAGTGGGCGGCA
5 -4 -4 -4 -8
-4 5 -4 -4 -8
-4 -4 5 -4 -8
-4 -4 -4 5 -8
-8 -8 -8 -8 0


Input 2:

1558 1652 1780
GCACTCACCGCCTTCCTGGTGGACGGGCTCCTGGTGGCTGTGCTGCTGCTGTGAGCGGGCCCCTGCTCCTCCATGCCCCCAGCTCTCCGGCTGGGTGGGCTTGGCCATGGTCAGCGTGAACGCGCCCCTCGGGGCTCCAGTGGAGAGTTCTTACGACACGTCCCCATCAGAAGGCACCAACCTCAACGCGCCCAACAGCCTGGGTGTCAGCGCCCTGTGTGCCATCTGCGGGGACCGGGCCACGGGCAAACACTACGGTGCCTCGAGCTGTGACGGCTGCAAGGGCTTCTTCCGGAGGAGCGTGCGGAAGAACCACATGTACTCCTGCAGATTTAGCCGGCAGTGCGTGGTGGACAAAGACAAGAGGAACCAGTGCCGCTACTGCAGGCTCAAGAAATGCTTCCGGGCTGGCATGAAGAAGGAAGCCGTCCAGAATGAGCGGGACCGGATCAGCACTCGAAGGTCAAGCTATGAGGACAGCAGCCTGCCCTCCATCAATGCGCTCCTGCAGGCGGAGGTCCTGTCCCGACAGATCACCTCCCCCGTCTCCGGGATCAACGGCGACATTCGGGCGAAGAAGATTGCCAGCATCGCAGATGTGTGTGAGTCCATGAAGGAGCAGCTGCTGGTTCTCGTTGAGTGGGCCAAGTACATCCCAGCTTTCTGCGAGCTCCCCCTGGACGACCAGGTGGCCCTGCTCAGAGCCCATGCTGGCGAGCACCTGCTGCTCGGAGCCACCAAGAGATCCATGGTGTTCAAGGACGTGCTGCTCCTAGGCAATGACTACATTGTCCCTCGGCACTGCCCGGAGCTGGCGGAGATGAGCCGGGTGTCCATACGCATCCTTGACGAGCTGGTGCTGCCCTTCCAGGAGCTGCAGATCGATGACAATGAGTATGCCTACCTCAAAGCCATCATCTTCTTTGACCCAGATGCCAAGGGGCTGAGCGATCCAGGGAAGATCAAGCGGCTGCGTTCCCAGGTGCAGGTGAGCTTGGAGGACTACATCAACGACCGCCAGTATGACTCGCGTGGCCGCTTTGGAGAGCTGCTGCTGCTGCTGCCCACCTTGCAGAGCATCACCTGGCAGATGATCGAGCAGATCCAGTTCATCAAGCTCTTCGGCATGGCCAAGATTGACAACCTGTTGCAGGAGATGCTGCTGGGAGGTCCGTGCCAAGCCCAGGAGGGGCGGGGTTGGAGTGGGGACTCCCCAGGAGACAGGCCTCACACAGTGAGCTCACCCCTCAGCTCCTTGGCTTCCCCACTGTGCCGCTTTGGGCAAGTTGCTTAACCTGTCTGTGCCTCAGTTTCCTCACCAGAAAAATGGGAACAAGGCAATGGTCTATTTGTTCAGGCACCGAGAACCTAGCACGTGCCAGTCACTGTTCTAAGTGCTGGCAATTCAGCAAAGAACAAGATCTTTGCCCTCGGGGAGGCTGTGTGTGTGTGAGTATGTATGGATGCGTGGATATCTGTGTATATGCCCGTATGTGCGTGCATGTGTATATAAAGCCTCACATTTTATGATTTTGAAATAAACAGGTAATATGATAGA
AGATCTTCCCAGAGGACGGTTTGAAAGGAAGGCAGAGAGGGCACTGGGAGGAGGCAGTGGGAGGGCGGAGGGCGGGGGCCTTCGGGGTGGGCGCCCAGGGTAGGGCAGGTGGCCGCGGCGTGGAGGCAGGGAGAATGCGACTCTCCAAAACCCTCGTCGACATGGACATGGCCGACTACAGTGCTGCACTGGACCCAGCCTACACCACCCTGGAATTTGAGAATGTGCAGGTGTTGACGATGGGCAATGACACGTCCCCATCAGAAGGCACCAACCTCAACGCGCCCAACAGCCTGGGTGTCAGCGCCCTGTGTGCCATCTGCGGGGACCGGGCCACGGGCAAACACTACGGTGCCTCGAGCTGTGACGGCTGCAAGGGCTTCTTCCGGAGGAGCGTGCGGAAGAACCACATGTACTCCTGCAGATTTAGCCGGCAGTGCGTGGTGGACAAAGACAAGAGGAACCAGTGCCGCTACTGCAGGCTCAAGAAATGCTTCCGGGCTGGCATGAAGAAGGAAGCCGTCCAGAATGAGCGGGACCGGATCAGCACTCGAAGGTCAAGCTATGAGGACAGCAGCCTGCCCTCCATCAATGCGCTCCTGCAGGCGGAGGTCCTGTCCCGACAGATCACCTCCCCCGTCTCCGGGATCAACGGCGACATTCGGGCGAAGAAGATTGCCAGCATCGCAGATGTGTGTGAGTCCATGAAGGAGCAGCTGCTGGTTCTCGTTGAGTGGGCCAAGTACATCCCAGCTTTCTGCGAGCTCCCCCTGGACGACCAGGTGGCCCTGCTCAGAGCCCATGCTGGCGAGCACCTGCTGCTCGGAGCCACCAAGAGATCCATGGTGTTCAAGGACGTGCTGCTCCTAGGCAATGACTACATTGTCCCTCGGCACTGCCCGGAGCTGGCGGAGATGAGCCGGGTGTCCATACGCATCCTTGACGAGCTGGTGCTGCCCTTCCAGGAGCTGCAGATCGATGACAATGAGTATGCCTACCTCAAAGCCATCATCTTCTTTGACCCAGATGCCAAGGGGCTGAGCGATCCAGGGAAGATCAAGCGGCTGCGTTCCCAGGTGCAGGTGAGCTTGGAGGACTACATCAACGACCGCCAGTATGACTCGCGTGGCCGCTTTGGAGAGCTGCTGCTGCTGCTGCCCACCTTGCAGAGCATCACCTGGCAGATGATCGAGCAGATCCAGTTCATCAAGCTCTTCGGCATGGCCAAGATTGACAACCTGTTGCAGGAGATGCTGCTGGGAGGTCCGTGCCAAGCCCAGGAGGGGCGGGGTTGGAGTGGGGACTCCCCAGGAGACAGGCCTCACACAGTGAGCTCACCCCTCAGCTCCTTGGCTTCCCCACTGTGCCGCTTTGGGCAAGTTGCTTAACCTGTCTGTGCCTCAGTTTCCTCACCAGAAAAATGGGAACAAGGCAATGGTCTATTTGTTCAGGCACCGAGAACCTAGCACGTGCCAGTCACTGTTCTAAGTGCTGGCAATTCAGCAAAGAACAAGATCTTTGCCCTCGGGGAGGCTGTGTGTGTGTGAGTATGTATGGATGCGTGGATATCTGTGTATATGCCCGTATGTGCGTGCATGTGTATATAAAGCCTCACATTTTATGATTTTGAAATAAACAGGTAATATGATAGA
GCACTCACCGCCTTCCTGGTGGACGGGCTCCTGGTGGCTGTGCTGCTGCTGTGAGCGGGCCCCTGCTCCTCCATGCCCCCAGCTCTCCGGCTGGGTGGGCTTGGCCATGGTCAGCGTGAACGCGCCCCTCGGGGCTCCAGTGGAGAGTTCTTACGGTCTGCAGTTTCCATGGAGACCGCCTCCCACCATCCCTGAAATCTCATTGTGACCAGTATTAAGGGATTAACTCTGCCCAGCGGCCCTCGCAGGGTCTGGGGTGCTGAGAGGGGCCAGCAGGAGCTCCCTCAAGGATGAAGAGGTTGTGCACTGTGCGGGACCCCATAGCAGCAGGAGGAGGATGTCGGACTGGGGCCAGGGCTTCCCCCAGGACCCACCAGACACGTCCCCATCAGAAGGCACCAACCTCAACGCGCCCAACAGCCTGGGTGTCAGCGCCCTGTGTGCCATCTGCGGGGACCGGGCCACGGGCAAACACTACGGTGCCTCGAGCTGTGACGGCTGCAAGGGCTTCTTCCGGAGGAGCGTGCGGAAGAACCACATGTACTCCTGCAGATTTAGCCGGCAGTGCGTGGTGGACAAAGACAAGAGGAACCAGTGCCGCTACTGCAGGCTCAAGAAATGCTTCCGGGCTGGCATGAAGAAGGAAGCCGTCCAGAATGAGCGGGACCGGATCAGCACTCGAAGGTCAAGCTATGAGGACAGCAGCCTGCCCTCCATCAATGCGCTCCTGCAGGCGGAGGTCCTGTCCCGACAGATCACCTCCCCCGTCTCCGGGATCAACGGCGACATTCGGGCGAAGAAGATTGCCAGCATCGCAGATGTGTGTGAGTCCATGAAGGAGCAGCTGCTGGTTCTCGTTGAGTGGGCCAAGTACATCCCAGCTTTCTGCGAGCTCCCCCTGGACGACCAGGTGGCCCTGCTCAGAGCCCATGCTGGCGAGCACCTGCTGCTCGGAGCCACCAAGAGATCCATGGTGTTCAAGGACGTGCTGCTCCTAGGCAATGACTACATTGTCCCTCGGCACTGCCCGGAGCTGGCGGAGATGAGCCGGGTGTCCATACGCATCCTTGACGAGCTGGTGCTGCCCTTCCAGGAGCTGCAGATCGATGACAATGAGTATGCCTACCTCAAAGCCATCATCTTCTTTGACCCAGATGCCAAGGGGCTGAGCGATCCAGGGAAGATCAAGCGGCTGCGTTCCCAGGTGCAGGTGAGCTTGGAGGACTACATCAACGACCGCCAGTATGACTCGCGTGGCCGCTTTGGAGAGCTGCTGCTGCTGCTGCCCACCTTGCAGAGCATCACCTGGCAGATGATCGAGCAGATCCAGTTCATCAAGCTCTTCGGCATGGCCAAGATTGACAACCTGTTGCAGGAGATGCTGCTGGGAGGTCCGTGCCAAGCCCAGGAGGGGCGGGGTTGGAGTGGGGACTCCCCAGGAGACAGGCCTCACACAGTGAGCTCACCCCTCAGCTCCTTGGCTTCCCCACTGTGCCGCTTTGGGCAAGTTGCTTAACCTGTCTGTGCCTCAGTTTCCTCACCAGAAAAATGGGAACAAGGCAATGGTCTATTTGTTCAGGCACCGAGAACCTAGCACGTGCCAGTCACTGTTCTAAGTGCTGGCAATTCAGCAAAGAACAAGATCTTTGCCCTCGGGGAGGCTGTGTGTGTGTGAGTATGTATGGATGCGTGGATATCTGTGTATATGCCCGTATGTGCGTGCATGTGTATATAAAGCCTCACATTTTATGATTTTGAAATAAACAGGTAATATGATAGA
5 -4 -4 -4 -8
-4 5 -4 -4 -8
-4 -4 5 -4 -8
-4 -4 -4 5 -8
-8 -8 -8 -8 0



Input 3:

1734 1825 2791
AGAGCAGAGCGGAGCGCCGCGCACCCCGCCGCGCCCCGGTGCACGTCCAGCTCTCCGCACATGCAGCGCAGCCTTTCGCCGATTGTATGGTCCAGGCCTCGATGAGGAGCCCAAATATGGAGACGTTCAAACAGCAGAAGGTGGAGGACTTTTATGATATTGGAGAGGAGCTGGGCAGTGGCCAGTTTGCCATCGTGAAGAAGTGCCGGGAGAAGAGCACGGGGCTGGAGTATGCAGCCAAGTTCATTAAGAAGAGGCAGAGCCGGGCCAGCCGTCGGGGCGTGTGCCGGGAGGAAATCGAGCGGGAGGTGAGCATCCTGCGGCAGGTGCTGCACCCCAACATCATCACGCTGCACGACGTCTATGAGAACCGCACCGACGTGGTGCTCATCCTTGAGCTAGTGTCCGGAGGAGAACTGTTTGATTTCCTGGCCCAGAAGGAGTCGTTAAGTGAGGAGGAAGCCACCAGCTTCATTAAGCAGATCCTGGATGGGGTGAATTACCTTCACACAAAGAAAATTGCTCACTTTGATCTCAAGCCAGAAAACATCATGTTGTTAGACAAGAATATCCCAATTCCACACATCAAGCTGATTGACTTTGGCCTGGCTCACGAAATAGAAGATGGAGTTGAATTTAAAAACATTTTTGGGACACCTGAATTTGTTGCTCCAGAAATCGTGAACTATGAGCCACTGGGACTGGAGGCCGACATGTGGAGCATTGGAGTCATCACCTATATCCTTCTAAGTGGAGCGTCCCCCTTCCTGGGAGACACAAAACAAGAAACCCTGGCAAATATCACTGCTGTGAGTTACGACTTTGATGAGGAATTCTTCAGCCAGACAAGCGAGCTGGCCAAGGACTTCATTCGGAAGCTTCTTGTGAAAGAGACCCGGAAACGGCTTACCATCCAAGAGGCTCTCAGACATCCCTGGATCACGCCGGTGGACACCCAGCAAGCTATGGTACGCAGAGAGTCCGTGGTCAACCTGGAGAATTTTAAGAAGCAGTATGTCCGCAGGCGGTGGAAGCTGTCCTTCAGCATCGTCTCCTTGTGCAACCACCTCACTCGCTCCCTGATGAAGAAGGTACATCTGAGGACAAGCGAGGACCTGAGGAACTGCGAGAGTGACACAGAGGAGAACATCGCCAGGAGGAAAGCCCTTCACCCCCGGAGGAGGAGCAGTACCTCCTAACTGGCCCAGCTTGCAGTGGCTGCCAGGGAGGTCCAAGTTCCTGCCGCCCTGCTGTGCAAGCTCCCGGACCCTGCTTGACATCAGGATCCAGACATTCTGTGTTCCTGAGCACTTTGCAAGAGAGAGGAGTCTGCAGGACTCAGAACTTTCCGGAGACCCTGGGAGTTGTGGCTGTCTCCCGGTGGGGAACCTCCAGCATTCCTCTGGCTTGTAGTTCTCCAGAAAACTGGCTTTCATCTGTCTGCTAACCTCAGAAGCTGGAATTGGGTGTGGACTAAGGAAATGGATCTCAAGGAGTATCTTTTTTTTTTTTAACCACAGGTTAAAGGTCAGATTTAGGCAGCTTTCCTCACAGAGCCTACCCTGTCAAGCTCGTGAGTAAAGACTCTCTAGAGGGAGGGACCAATCCTGTGACTTAACAGAATCCATAAGGAGTCAGGCTGTTTAACGTCAGACTGTGTCTGCCAGCCTCTTGCCAGCCCACTGTGTTGTAGGTTTTTTCTCATTTTTATTATTAAATTTCTTGTTTATCTAA
GACGCTCCGCGGGCGGGCGCGCAGCGAGCAGATCTGAGCCGAGGGCCGCACGCCCCGCCGAGCCCCTCGTGCCCACCGCCTGCCGCTCAGACTACCGCCGACTGTCTGCTTTAGGCCTCCATGAGGAGCCCAAACATGGAGACGTTCAAACAGCAGAAGGTGGAGGACTTTTACGACATCGGGGAGGAGCTGGGGAGCGGCCAGTTTGCCATCGTGAAGAAGTGCCGGGAGAAGAGCACGGGACTGGAGTACGCCGCCAAGTTCATCAAGAAGCGGCAGAGCCGGGCCAGCCGGCGGGGCGTGTGCCGGGAAGAGATTGAGCGGGAGGTGGGCATCCTGCGGCAGGTGCTGCACCCCAACGTCATCACGCTGCACGACGTCTTTGAGAACCGCACCGACGTGGTGCTCATCCTCGAGCTAGTGTCTGGAGGAGAGCTCTTCGACTTCCTGGCCCAGAAGGAGTCCCTGAGTGAGGAGGAGGCGACCAGCTTCATTAAGCAGATCCTGGATGGGGTGAACTACCTTCATGCCAAGAAAATTGCTCACTTTGATCTCAAGCCAGAAAACATTATGTTGTTGGACAAGAATATTCCCATTCCACACATCAAGCTGATTGACTTTGGCCTGGCTCATGAAATAGAAGATGGAGTTGAATTTAAGAACATTTTTGGAACTCCAGAATTTGTTGCTCCAGAAATTGTGAACTATGAGCCCCTGGGACTGGAGGCTGACATGTGGGGCATAGGCGTCATCACCTACATCCTCCTCAGCGGAGCATCCCCTTTCCTGGGAGACACAAAGCAGGAAACACTGGCAAATATCACAGCAGTGAGTTACAACTTTGACGAGGAATTCTTCAGCCAGACGAGCGAGCTGGCCAAGGACTTCATCCGGAAACTTCTGGTTAAAGAGACCCGGAAACGGCTCACCATCCAAGAGGCTCTCAGACACCCCTGGATCACGCCAGTGGACAGCCAGCAAGCCATGGTGCGCAGGGAGTCTGTGGTCAACCTGGAAAATTTCAAGAAGCAGTACGTCCGCCGGCAGTGGAAGCTCTCCTTCAGCATCGTCTCCTTGTGTAACCACCTAACCCGCGCGCTGATGAAGAAGGTGCACCTGAGGCAGGATGAGGACCTGAGGAATTGTGAGAGTGACACAGAGGAGGAAGTGGCCAAAAGGAAAGCCCTCCACCCCCGGAGGAGGAGCAGTACCTCCTAACTGGCCCAGCTCCAGGTGGCCACCAGGGAGGCCCAGGCCCAGCAGGGCTCCTTTCTCCGTGGACTCTTGGACTCCACTTGTCACCAGCACCCAGGCATTCTGCATCCCTGAGCACTTTTCAAGAGAGGTGGCCATGCAGAATTGAGGAGAATTTGCAGGGGAGCCAGGAGACCCTGGGCGCTGTGGCCATCTCTTACAGAGGACACTCCAGCGCTCCCAAAGCCCTTAATGCTCCATAAAACGGGCTTTCACCTGTCTGCCAACTTCAGAACCTGGGCTGCAGATGCAGCGCTAAGGGAAACGACCATCTTCATCATCCTGGGTGAAGGTCAGACTCAGGCAGCTTTCGTCACGGGATGAGGGAGTTCAGAACCAGCCTCGTCAAAAACTATACCAGGAAGACAGAGGCCTCCCCTATGGGATAAAGAGTGAAGGGAATCTTGGGGTGTAGGGGACCAATCCTGTGACCTTCCAGAACCCACATGGAGGCACCATGTCATGCTGACCAACATCACATTTTTTAAAGCAGCCCACTGTGTTGTCATTTTTTTTCACTTTTATTAAACTTCTGGTTTACTGCTGCTCAAAAAAAAAAAAAAAAAAAAAA
CTCGGCTCCTAGGCTGCTCGGCGGGCGGGTGCCGGGCGCTCTGGGAGGAGAGGACTGCAGGGCCGAGCCCAGCGCACCCCGCCGCGTCCCCCGTTCCCGCCGCGCCCGCCGCGCCCGCCGCGCCCGCCGCGCCCGCCGCTCCCGCCGCGCCTGCCGCGGCCGCGACCGCGGCAGCTCAGCCTCCCGCCGATTGTATGTTCCAGGCCTCAATGAGGAGTCCAAACATGGAGCCATTCAAGCAGCAGAAGGTGGAGGACTTTTATGACATCGGAGAGGAGCTGGGGAGTGGCCAGTTTGCCATCGTGAAGAAGTGCCGGGAGAAGAGCACGGGGCTTGAGTATGCAGCCAAGTTCATCAAGAAGCGGCAGAGCCGGGCGAGCCGGCGCGGTGTGAGCCGGGAGGAGATCGAGCGGGAGGTGAGCATCCTGCGGCAGGTGCTGCACCACAATGTCATCACGCTGCACGACGTCTATGAGAACCGCACCGACGTGGTGCTCATCCTTGAGCTAGTGTCTGGAGGAGAGCTCTTCGATTTCCTGGCCCAGAAGGAGTCACTGAGTGAGGAGGAGGCCACCAGCTTCATTAAGCAGATCCTGGATGGGGTGAACTACCTTCACACAAAGAAAATTGCTCACTTTGATCTCAAGCCAGAAAACATTATGTTGTTAGACAAGAATATTCCCATTCCACACATCAAGCTGATTGACTTTGGTCTGGCTCACGAAATAGAAGATGGAGTTGAATTTAAGAATATTTTTGGGACGCCGGAATTTGTTGCTCCAGAAATTGTGAACTACGAGCCCCTGGGTCTGGAGGCTGACATGTGGAGCATAGGCGTCATCACCTACATCCTCTTAAGTGGAGCATCCCCTTTCCTGGGAGACACGAAGCAGGAAACACTGGCAAATATCACAGCAGTGAGTTACGACTTTGATGAGGAATTCTTCAGCCAGACGAGCGAGCTGGCCAAGGACTTTATTCGGAAGCTTCTGGTTAAAGAGACCCGGAAACGGCTCACAATCCAAGAGGCTCTCAGACACCCCTGGATCACGCCGGTGGACAACCAGCAAGCCATGGTGCGCAGGGAGTCTGTGGTCAATCTGGAGAACTTCAGGAAGCAGTATGTCCGCAGGCGGTGGAAGCTTTCCTTCAGCATCGTGTCCCTGTGCAACCACCTCACCCGCTCGCTGATGAAGAAGGTGCACCTGAGGCCGGATGAGGACCTGAGGAACTGTGAGAGTGACACTGAGGAGGACATCGCCAGGAGGAAAGCCCTCCACCCACGGAGGAGGAGCAGCACCTCCTAACTGGCCTGACCTGCAGTGGCCGCCAGGGAGGTCTGGGCCCAGCGGGGCTCCCTTCTGTGCAGACTTTTGGACCCAGCTCAGCACCAGCACCCGGGCGTCCTGAGCACTTTGCAAGAGAGATGGGCCCAAGGAATTCAGAAGAGCTTGCAGGCAAGCCAGGAGACCCTGGGAGCTGTGGCTGTCTTCTGTGGAGGAGGCTCCAGCATTCCCAAAGCTCTTAATTCTCCATAAAATGGGCTTTCCTCTGTCTGCCATCCTCAGAGTCTGGGGTGGGAGTGTGGACTTAGGAAAACAATATAAAGGACATCCTCATCATCACGGGGTGAAGGTCAGACTAAGGCAGCCTTCTTCACAGGCTGAGGGGGTTCAGAACCAGCCTGGCCAAAAATTACACCAGAGAGACAGAGTCCTCCCCATTGGGAACAGGGTGATTGAGGAAAGTGAACCTTGGGTGTGAGGGACCAATCCTGTGACCTCCCAGAACCATGGAAGCCAGGACGTCAGGCTGACCAACACCTCAGACCTTCTGAAGCAGCCCATTGCTGGCCCGCCATGTTGTAATTTTGCTCATTTTTATTAAACTTCTGGTTTACCTGATGCTTGGCTTCTTTTAGGGCTACCCCCATCTCATTTCCTTTAGCCCGTGTGCCTGTAACTCTGAGGGGGGGCACCCAGTGGGGTGCTGAGTGGGCAGAATCTCAGAAGGTCCTCCTGAACCGTCCGCGCAGGCCTGCAGTGGGCCTGCCTCCTCCTTGCTTCCCTAACAGGAAGGTGTCCAGTTCAAGAGAACCCACCCAGAGACTGGGAGTGGTGGCTCACGCCTATAATCCCTGCGCTTTGGCAGTCCGAGGCAGGGGAATTGCTTGAACTCAGGAGTTGGAGACCAGCCTGGGCAACATGGCAAAACGCAGTCTGTACAAAAAATACAAAAAATTAGCCAGGTGTAGGGGTAGGCACCTGGCATCCCAGCTACTCCAGGGGCTGAGGTGACAGCATTGCTTAAGCCCAGAAGGTCGAGGCTGCAGTGAGCTGAGATCACGCCACTGCACTCCAGTCTGGGTGACAGAGAGAGACCATATCCAAAAAAAAAAAAAGTTGCCAGAGACGAGTATGCCCATGCTCCCTCTACCTCACTGCCACCACTCCTGCTGTTAGGAGCTGAGTGTGTCTCCCTAAAATTTCTATGTTGAAGTCTTAACCCTTGGTACCACAGAATATCACTGTATTTGGAGATGGGGTCTTTAGAAAGGCACTTAAATTAAAATGAGCTCACTGATATGGGCCCCGATGCAATATAATTGGTGTCCTTATAAGAAGGGGAGGTTAGGACACGCAGGAAAGACCACATGAAGGCCCAGGAGTGGGAGGGGGAATAGCCATCGACAAACTAAGGGGGCCTCAGAGGAAACCAACCCTGCTGACACCTCAATCTTAGACTCTGGCCTCAAAAATTGTAAGAAAATAAACTTCTGTCTTTTAAGCCA
5 -4 -4 -4 -8
-4 5 -4 -4 -8
-4 -4 5 -4 -8
-4 -4 -4 5 -8
-8 -8 -8 -8 0




Input 4:

4391 4739 4746
AGAGGACAGTTTGAAAGAGAGGAAGGCAGAGAAGGGACCTGGGAGGAGGCAGGAGGAGGGCGGGGACGGGGGGGGCTGGGGCTCAGCCCAGGGGCTTGGGTGGCATCCTGGGCCGGGCAGGACAGGGGGCTAAGGCGTGGGTAGGGGAGAATGCGACTCTCTAAAACCCTTGCCGGCATGGATATGGCCGACTACAGCGCTGCCCTGGACCCAGCCTACACCACCCTGGAGTTTGAAAATGTGCAGGTGTTGACCATGGGCAATGACACGTCCCCATCTGAAGGTGCCAACCTCAATTCATCCAACAGCCTGGGCGTCAGTGCCCTGTGCGCCATCTGTGGCGACCGGGCCACCGGCAAACACTACGGAGCCTCGAGCTGTGACGGCTGCAAGGGGTTCTTCAGGAGGAGCGTGAGGAAGAACCACATGTACTCCTGCAGGTTTAGCCGACAATGTGTGGTAGACAAAGATAAGAGGAACCAGTGTCGTTACTGCAGGCTTAAGAAGTGCTTCCGGGCTGGCATGAAGAAGGAAGCTGTCCAAAATGAGCGGGACCGGATCAGCACGCGGAGGTCAAGCTACGAGGACAGCAGCCTGCCCTCCATCAACGCGCTCCTGCAGGCAGAGGTTCTGTCCCAGCAGATCACCTCTCCCATCTCTGGGATCAATGGCGACATTCGGGCAAAGAAGATTGCCAACATCACAGACGTGTGTGAGTCTATGAAGGAGCAGCTGCTGGTCCTGGTCGAGTGGGCCAAGTACATCCCGGCCTTCTGCGAACTCCTTCTGGATGACCAGGTGGCGCTGCTCAGGGCCCACGCCGGTGAGCATCTGCTGCTTGGAGCCACCAAGAGGTCCATGGTGTTTAAGGACGTGCTGCTCCTAGGCAATGACTACATCGTCCCTCGGCACTGTCCAGAGCTAGCGGAGATGAGCCGTGTGTCCATCCGCATCCTCGATGAGCTGGTCCTGCCCTTCCAAGAGCTGCAGATTGATGACAATGAATATGCCTGCCTCAAAGCCATCATCTTCTTTGATCCAGATGCCAAGGGGCTGAGTGACCCGGGCAAGATCAAGCGGCTGCGGTCACAGGTGCAAGTGAGCCTGGAGGATTACATCAACGACCGGCAGTACGACTCTCGGGGCCGCTTTGGAGAGCTGCTGCTGCTGTTGCCCACGCTGCAGAGCATCACCTGGCAGATGATCGAACAGATCCAGTTCATCAAGCTCTTCGGCATGGCCAAGATTGACAACCTGCTGCAGGAGATGCTTCTCGGAGGGTCTGCCAGTGATGCACCCCACACCCACCACCCCCTGCACCCTCACCTGATGCAAGAACACATGGGCACCAATGTCATTGTTGCTAACACGATGCCCTCTCACCTCAGCAATGGACAGATGTGTGAGTGGCCCCGACCCAGGGGGCAGGCAGCCACTCCCGAGACTCCACAGCCATCACCACCAAGTGGCTCGGGATCTGAATCCTACAAGCTCCTGCCAGGAGCCATCACCACCATCGTCAAGCCTCCCTCTGCCATTCCCCAGCCAACGATCACCAAGCAAGAAGCCATCTAGCAAGCTGCTGGGGGGGTCAGGGGTTCTGCTGGCTCATACCCTCAGAAGAGCACCTGGGAGTAACCTAGTCATGGCAAAGAAGATGTGACACGAGGGACCAGTCCCAGAGCAGCTACAGAAAGGGTGTGAGGCCCCAAAACCGTGTGCTGAGGGGCGAATGCGTCGCCACCCCTGACCCCGCATCTGGAGGGCGGGGCTTTGCTTGAGAAGACCCCAGGGAGGACTGTCTTCCACTGCCTGGACTCCTCTCAAGTTGAAGTCATCGTCTTCATCTTCCTCCGTATCTTCTTCCCTCAACTTCTTCACCCCTGAAGGACGACTGTCTGCAGATGTTGCAGGACCTTGTTTTAAAATCAACTCCCTTCTCTCCCAGCGGGGGGCCTCTTCCTTCCTGGTGCTGGTCAGGGGGCCTGGAAACAAACTTTCTGAGGCTGGGTCAGCTTGCCTTATAGTACTCCTCTCCTGCTATGCCAACCTCAGGTGACCTGCTACCATCCTCTATACCTTCCTCCGCCATCTGACTTCTCTAAAGCCATCTCTCTGGAGGCTGAGGAAGCTGTGGTAACCATTTCCCCACTCATTCTGAGAGCCTTCTGTAAGCACTGACCTGGGTAAGGCAGAGGGTAGGAGTCACCATCCCTCCTCTGCCAATATCGCTACAACTCCTGCCTCCAGCACTAGGCTATAACTTTGGAGTGATAAGTCCTATGGCTTTCTACAGTAGAGAACCACCCAAGGGTGTCGATTATAACAGAATGTGGAGAGTGGGTGGCCGTCATTGGGAAAGCATCGAGAAAGAGGCGAGCTTTGCATCTGTCCCTTGACAGGGAAGGTAGGCTTCTGGCTAGCAGAGCAGGTGACACAAACCAGTTTATTGGAGAACAGCCTGGACAAAGGCCCATAGGTAGGTAAAATAGTATGGGAGGGAGGCAATGAAGAAATCAGTTCCCATGGAGTTGTGACAGGGTACACACTGGGGACCATTGAATGACAAACTGAGGTCAGGGGTAGCTGCAGTGTGGGGCTGTCAGAAGATGAATACAGCATCCCGCAGAGGTAGGATATGAGGAGGCTATACTGGAGCGTAGGGATGAGATAAAGGGATGGATCCGAGTCCTCCCGGGGCCTGCCAAGCTTTTCCATACTTCCAGATGATGTTATAAGGCATTAAACAGCCACCATCGCATAGAACCTTCCCTGTAACCCAGACATTGTCAAGGAAGATATACGTAGAGGATCTTAACTGACTCACAGGAAGCACTTGTCCCCCCTGGCACGGAATCCAGAGGGTTCCTCGTCCTTTACCAGTGTCAACCCCAGAGGCTTTCTCTCTCCAGAACTGGCCAGCTAGAGACCGTTCTAAAGTCCACTGGAAGTCAAGAATCTCGTTTACTGATAATAGTAAAGTTGATTCATGACCCCTGTCCTTTTTTTTCTACTGATCTACCCAAGTGTAGGTGAGCCGCAGCAGGGAGTGATTCCTAGAAGACGGATCAGTCTAGTCTGGCAGTCAAGGCTCAGGAGTTTGGGAGAGGGGCAGGAGAAGGATAAGAAAGCCTGGGTTTTAGGCTTGCCTGGGAAGCTACAGTCAAGGTGCATTCTGGGAGCTACTCATCCCCAGCAGTTAGCGCTCCGCCCCGGTTGACTCTTGATGGCTTTGCGGAGCCCCTGCAAAGTGTCACTAGTCAATGGGAACAAGAGGAATGTCCCCTGGTCTGGAAGTGTGCTAAGTGGAAGGAATGGGCTGTGAGACTGGATAGTTATGGTGCATCAAGGCTGATCCTTCTGATTGGGTGGGGCGAGCATCCCAGTGTCCAAAAATTCCAGCCTAAATGACAGGTCCTCTGAAAAAGAGGTGCTGAGGAGTAATGGGGCCAGCTGATTAAAGAAAAAGAACCCCCACACAACAGGACTGTCAGGACAGATTGAGTTAACCCCTCAAGCCAAGTCCCGGGTGTCAGGAACAGTTGTCCATGCTCAGAGCCCTCAAGCCATCCTTGGCCACTCTCACTCCAGTGCCCCCCAGAGACCCCAGCCAGATGGCTCAGACTGTCCTGCATGAAGGCAGGAGAGCTGAACTCTCTCTGGTCCTTGTCTTTCCCAATCTTTGTCCCTCCATCCCCAGTGGCATCAGGAGAGGAGTAGGTAATGTTGGCCTTCAGTGGTAGCAGTCTTCTGGGGCAGGGGTCAGCCACTGTCCCAATCAGTCCTTTCTGAAGGAGAAACCCATTCCACATTAACAAATTTATTACAGTACAGGGAACATGGAATAAAGGAAAGTTTACTCTTCTGATTATAAGCTGAGGATGCTATGTTGCAGTTTGTTTGCTTGTTTTTTTCTTCTGAGCTTTGTTTCTAGTACACGATATGACGGGACCAAGTACAAGCTGGTGGTGGACAGAGCTGGGTGCCACAGTTTTCCACCAAGAGCAGCCTCTTTTCTTCATGGAGTTCTCAGAACCTTTCAGGGTTCAGGAGGCTCCCCTGAGAATAGACAGGAGAGGGTCAGAAGCAGACGTCCTCCTTTTCTTGTGATAACCACGCTACTTGCCTTTGCTAGAGCTCTCTGTGGCCAACCCTGGGAAATGCTAATCATGACCTTCACACCAAACATTCAGAAGTAGGCTGTGTCCCATCAGATCAATCTGCACCTTCCTGTGGTTGTGCAAACATCACGGGGCCCTACCCTGATCCCCAAGGCCCCACCATCACTGCCCAAGGGGGTAAAAAAGAGAAAAAGCCCTCAAAAACAGTTCTTACTCCTGTGTTTTAGCAAAAATTTATCAAACAAAATAAATGGTACTTATGTTTTCTAA
AGATCTTCCCAGAGGACGGTTTGAAAGGAAGGCAGAGAGGGCACTGGGAGGAGGCAGTGGGAGGGCGGAGGGCGGGGGCCTTCGGGGTGGGCGCCCAGGGTAGGGCAGGTGGCCGCGGCGTGGAGGCAGGGAGAATGCGACTCTCCAAAACCCTCGTCGACATGGACATGGCCGACTACAGTGCTGCACTGGACCCAGCCTACACCACCCTGGAATTTGAGAATGTGCAGGTGTTGACGATGGGCAATGACACGTCCCCATCAGAAGGCACCAACCTCAACGCGCCCAACAGCCTGGGTGTCAGCGCCCTGTGTGCCATCTGCGGGGACCGGGCCACGGGCAAACACTACGGTGCCTCGAGCTGTGACGGCTGCAAGGGCTTCTTCCGGAGGAGCGTGCGGAAGAACCACATGTACTCCTGCAGATTTAGCCGGCAGTGCGTGGTGGACAAAGACAAGAGGAACCAGTGCCGCTACTGCAGGCTCAAGAAATGCTTCCGGGCTGGCATGAAGAAGGAAGCCGTCCAGAATGAGCGGGACCGGATCAGCACTCGAAGGTCAAGCTATGAGGACAGCAGCCTGCCCTCCATCAATGCGCTCCTGCAGGCGGAGGTCCTGTCCCGACAGATCACCTCCCCCGTCTCCGGGATCAACGGCGACATTCGGGCGAAGAAGATTGCCAGCATCGCAGATGTGTGTGAGTCCATGAAGGAGCAGCTGCTGGTTCTCGTTGAGTGGGCCAAGTACATCCCAGCTTTCTGCGAGCTCCCCCTGGACGACCAGGTGGCCCTGCTCAGAGCCCATGCTGGCGAGCACCTGCTGCTCGGAGCCACCAAGAGATCCATGGTGTTCAAGGACGTGCTGCTCCTAGGCAATGACTACATTGTCCCTCGGCACTGCCCGGAGCTGGCGGAGATGAGCCGGGTGTCCATACGCATCCTTGACGAGCTGGTGCTGCCCTTCCAGGAGCTGCAGATCGATGACAATGAGTATGCCTACCTCAAAGCCATCATCTTCTTTGACCCAGATGCCAAGGGGCTGAGCGATCCAGGGAAGATCAAGCGGCTGCGTTCCCAGGTGCAGGTGAGCTTGGAGGACTACATCAACGACCGCCAGTATGACTCGCGTGGCCGCTTTGGAGAGCTGCTGCTGCTGCTGCCCACCTTGCAGAGCATCACCTGGCAGATGATCGAGCAGATCCAGTTCATCAAGCTCTTCGGCATGGCCAAGATTGACAACCTGTTGCAGGAGATGCTGCTGGGAGGGTCCCCCAGCGATGCACCCCATGCCCACCACCCCCTGCACCCTCACCTGATGCAGGAACATATGGGAACCAACGTCATCGTTGCCAACACAATGCCCACTCACCTCAGCAACGGACAGATGTGTGAGTGGCCCCGACCCAGGGGACAGGCAGCCACCCCTGAGACCCCACAGCCCTCACCGCCAGGTGGCTCAGGGTCTGAGCCCTATAAGCTCCTGCCGGGAGCCGTCGCCACAATCGTCAAGCCCCTCTCTGCCATCCCCCAGCCGACCATCACCAAGCAGGAAGTTATCTAGCAAGCCGCTGGGGCTTGGGGGCTCCACTGGCTCCCCCCAGCCCCCTAAGAGAGCACCTGGTGATCACGTGGTCACGGCAAAGGAAGACGTGATGCCAGGACCAGTCCCAGAGCAGGAATGGGAAGGATGAAGGGCCCGAGAACATGGCCTAAGGGCCACATCCCACTGCCACCCTTGACGCCCTGCTCTGGATAACAAGACTTTGACTTGGGGAGACCTCTACTGCCTTGGACAACTTTTCTCATGTTGAAGCCACTGCCTTCACCTTCACCTTCATCCATGTCCAACCCCCGACTTCATCCCAAAGGACAGCCGCCTGGAGATGACTTGAGGCCTTACTTAAACCCAGCTCCCTTCTTCCCTAGCCTGGTGCTTCTCCTCTCCTAGCCCCTGTCATGGTGTCCAGACAGAGCCCTGTGAGGCTGGGTCCAATTGTGGCACTTGGGGCACCTTGCTCCTCCTTCTGCTGCTGCCCCCACCTCTGCTGCCTCCCTCTGCTGTCACCTTGCTCAGCCATCCCGTCTTCTCCAACACCACCTCTCCAGAGGCCAAGGAGGCCTTGGAAACGATTCCCCCAGTCATTCTGGGAACATGTTGTAAGCACTGACTGGGACCAGGCACCAGGCAGGGTCTAGAAGGCTGTGGTGAGGGAAGACGCCTTTCTCCTCCAACCCAACCTCATCCTCCTTCTTCAGGGACTTGGGTGGGTACTTGGGTGAGGATCCCTGAAGGCCTTCAACCCGAGAAAACAAACCCAGGTTGGCGACTGCAACAGGAACTTGGAGTGGAGAGGAAAAGCATCAGAAAGAGGCAGACCATCCACCAGGCCTTTGAGAAAGGGTAGAATTCTGGCTGGTAGAGCAGGTGAGATGGGACATTCCAAAGAACAGCCTGAGCCAAGGCCTAGTGGTAGTAAGAATCTAGCAAGAATTGAGGAAGAATGGTGTGGGAGAGGGATGATGAAGAGAGAGAGGGCCTGCTGGAGAGCATAGGGTCTGGAACACCAGGCTGAGGTCCTGATCAGCTTCAAGGAGTATGCAGGGAGCTGGGCTTCCAGAAAATGAACACAGCAGTTCTGCAGAGGACGGGAGGCTGGAAGCTGGGAGGTCAGGTGGGGTGGATGATATAATGCGGGTGAGAGTAATGAGGCTTGGGGCTGGAGAGGACAAGATGGGTAAACCCTCACATCAGAGTGACATCCAGGAGGAATAAGCTCCCAGGGCCTGTCTCAAGCTCTTCCTTACTCCCAGGCACTGTCTTAAGGCATCTGACATGCATCATCTCATTTAATCCTCCCTTCCTCCCTATTAACCTAGAGATTGTTTTTGTTTTTTATTCTCCTCCTCCCTCCCCGCCCTCACCCGCCCCACTCCCTCCTAACCTAGAGATTGTTACAGAAGCTGAAATTGCGTTCTAAGAGGTGAAGTGATTTTTTTTCTGAAACTCACACAACTAGGAAGTGGCTGAGTCAGGACTTGAACCCAGGTCTCCCTGGATCAGAACAGGAGCTCTTAACTACAGTGGCTGAATAGCTTCTCCAAAGGCTCCCTGTGTTCTCACCGTGATCAAGTTGAGGGGCTTCCGGCTCCCTTCTACAGCCTCAGAAACCAGACTCGTTCTTCTGGGAACCCTGCCCACTCCCAGGACCAAGATTGGCCTGAGGCTGCACTAAAATTCACTTAGGGTCGAGCATCCTGTTTGCTGATAAATATTAAGGAGAATTCATGACTCTTGACAGCTTTTCTCTCTTCACTCCCCAAGTCAAGGGGAGGGGTGGCAGGGGTCTGTTTCCTGGAAGTCAGGCTCATCTGGCCTGTTGGCATGGGGGTGGGACAGTGTGCACAGTGTGGGGGCAGGGGAGGGCTAAGCAGGCCTGGGTTTGAGGGCTGCTCCGGAGACCGTCACTCCAGGTGCATTCTGGAAGCATTAGACCCCAGGATGGAGCGACCAGCATGTCATCCATGTGGAATCTTGGTGGCTTTGAGGACATTCTGGAAAATGCCACTGACCAGTGTGAACAAAAGGGATGTGTTATGGGGCTGGAGGTGTGATTAGGTAGGAGGGAAACTGTTGGACCGACTCCTGCCCCCTGCTCAACACTGACCCCTCTGAGTGGTTGGAGGCAGTGCCCCAGTGCCCAGAAATCCCACCATTAGTGATTGTTTTTTATGAGAAAGAGGCGTGGAGAAGTATTGGGGCAATGTGTCAGGGAGGAATCACCACATCCCTACGGCAGTCCCAGCCAAGCCCCCAATCCCAGCGGAGACTGTGCCCTGCTCAGAGCTCCCAAGCCTTCCCCCACCACCTCACTCAAGTGCCCCTGAAATCCCTGCCAGACGGCTCAGCCTGGTCTGCGGTAAGGCAGGGAGGCTGGAACCATTTCTGGGCATTGTGGTCATTCCCACTGTGTTCCTCCACCTCCTCCCTCCAGCGTTGCTCAGACCTCTGTCTTGGGAGAAAGGTTGAGATAAGAATGTCCCATGGAGTGCCGTGGGCAACAGTGGCCCTTCATGGGAACAATCTGTTGGAGCAGGGGGTCAGTTCTCTGCTGGGAATCTACCCCTTTCTGGAGGAGAAACCCATTCCACCTTAATAACTTTATTGTAATGTGAGAAACACAAAACAAAGTTTACTTTTTTGACTCTAAGCTGACATGATATTAGAAAATCTCTCGCTCTCTTTTTTTTTTTTTTTTTTTTTTTTGGCTACTTGAGTTGTGGTCCTAAAACATAAAATCTGATGGACAAACAGAGGGTTGCTGGGGGGACAAGCGTGGGCACAATTTCCCCACCAAGACACCCTGATCTTCAGGCGGGTCTCAGGAGCTTCTAAAAATCCGCATGGCTCTCCTGAGAGTGGACAGAGGAGAGGAGAGGGTCAGAAATGAACGCTCTTCTATTTCTTGTCATTACCAAGCCAATTACTTTTGCCAAATTTTTCTGTGATCTGCCCTGATTAAGATGAATTGTGAAATTTACATCAAGCAATTATCAAAGCGGGCTGGGTCCCATCAGAACGACCCACATCTTTCTGTGGGTGTGAATGTCATTAGGTCTTGCGCTGACCCCTGAGCCCCCATCACTGCCGCCTGATGGGGCAAAGAAACAAAAAACATTTCTTACTCTTCTGTGTTTTAACAAAAGTTTATAAAACAAAATAAATGGCGCATATGTTTTCTAA
CAGATCTTCCCAGAGGACGGTTTGAAAGGAAGGCAGAGAGGGCACTGGGAGGAGGCAGTGGGAGGGCGGAGGGCGGGGGCCTTCTGGGTGGGCGCCCAGGGCAGGGCAGGTGGCCGCGGCGTGGAGGCAGGGAGAATGCGACTCTCCAAAACCCTCGTCGACATGGACATGGCCGACTACAGTGCTGCACTGGACCCAGCCTACACCACCCTGGAATTTGAGAATGTGCAGGTGTTGACGATGGGCAATGACACGTCCCCATCAGAAGGCACCAACCTCAACGCACCCAACAGCCTGGGTGTCAGCGCCCTGTGTGCCATCTGCGGGGACCGGGCCACAGGCAAACACTACGGTGCCTCGAGCTGTGACGGCTGCAAGGGCTTCTTCCGGAGGAGCGTGCGGAAGAACCACATGTACTCCTGCAGATTTAGCCGGCAGTGCGTGGTGGACAAAGACAAGAGGAACCAGTGCCGCTACTGCAGGCTCAAGAAATGCTTCCGGGCTGGCATGAAGAAGGAAGCTGTCCAAAATGAGCGGGACCGGATCAGCACTCGAAGGTCAAGCTATGAGGACAGCAGCCTGCCCTCCATCAACGCGCTCCTGCAGGCGGAGGTCCTGTCCCGACAGATCACCTCCCCTGTCTCCGGGATCAACGGTGACATTCGGGCGAAGAAGATTGCCAGCATCGCAGATGTGTGTGAGTCCATGAAGGAGCAGCTGCTGGTTCTCGTTGAGTGGGCCAAGTACATCCCGGCTTTCTGCGAGCTCCCCCTGGACGACCAGGTGGCCCTGCTCAGAGCCCATGCTGGCGAGCACCTGCTGCTCGGAGCCACCAAGCGATCCATGGTGTTCAAGGACGTGCTGCTCCTAGGCAATGACTACATTGTCCCTCGGCACTGCCCGGAGCTGGCGGAGATGAGCCGGGTGTCCATACGCATCCTTGACGAGCTGGTGCTGCCCTTCCAGGAGCTGCAGATCGATGACAATGAGTATGCCTACCTCAAAGCCATCATCTTCTTTGACCCAGATGCCAAGGGGCTGAGCGATCCAGGGAAGATCAAGCGGCTGCGTTCCCAGGTGCAGGTGAGCTTGGAGGACTACATCAACGACCGCCAGTATGACTCGCGCGGCCGCTTTGGAGAGCTGCTGCTGCTGCTGCCCACCTTGCAGAGCATCACCTGGCAGATGATCGAGCAGATCCAGTTCATCAAGCTCTTCGGCATGGCCAAGATTGACAACCTGTTGCAGGAAATGCTGCTGGGAGGGTCCTCCAGCGATGCACCCCATGCCCACCACCCCCTGCACCCTCACCTGATGCAGGAACACATGGGAACCAACGTCATCGTTGCCAACACAATGCCCACTCACCTCAGCAACGGACAGATGTGTGAGTGGCCCCGACCCAGGGGACAGGCAGCCACCCCTGAGACCCCACAGCCCTCACCGCCAGGTGGCTCAGGGTCTGAGCCCTATAAGCTCCTGCCGGGAGCCGTCGCCACAATCGTCAAGCCCCTCTCTGCCATCCCCCAGCCGACCATCACCAAGCAGGAAGTTATCTAGCAAGCCGCTGGGGCTTGGGGGCTCCACTGGCTCCCCCCAGCCCCCTAAGAGAGCACCTGGTGATCACGTGGTCACGGCAAAGGAAGACGTGATGCCAGGACCAGTCCCAGAGCAGGAATGGGAAGGATGAAGGCCCGAGAACATGGCCTAAGGGCCACATCCCACTGCCACCCTTGACGCCCTGCTCTGGATAACGAGACTTTGACTTGGGGAGACCTCTACTGCCTTGGACAACTTTTCTCATGTTGAAGGCACTGCCTTCACCTTCACCTTCATCCATGTCCAACCCCCGACTTCACCCCAAAGGACAGCCGTCTGGAGATGACTTGAGGCCTTACTTAAACCCAGCTCCCTTCTTCCCTAGCCTGGTGCTTCTTCTCTCCTAGCCCCGGTCATGGTGTCCAGACAGAGCCCTGTGTCCAGACAGAGCCCTGTGAGGCTGGGTCCAATTGTGGCACTTGGGGCACCTTGCTCCTCCTTCTGCTGCTGCCCCCACCTCTGCTGCCTCTCTCTGCTGTCACCTTGCTCAGCCATCCCATCTTCTCCAACACCACCTCTCCAGAGGCCAAGGAGGCCTCGGAAACGATTCCCCCAGTCATTCTGGGAACATGTTGTAAGCACTGACTGGGACCAGGCACCAGGCAGGGTCTAGAAGGCTGTGGTGAGGGAAGACGCCTTTCTCCTCCAACCCAACCGCATCCTCCTTCTTCAGGGACTTGGGTGGGTACTTGGGTGAGGATCCCTGAAGGCCTTCAACCAGAGAAAACAAACCCAGGTTGGCGACTGCAACAGGAACTTGGAGTGGAGAGGAAAAGCATCAGAAAGAGGCAGACCATCCACCAGGCCTTTGAGAAAGGGTAGAATTCTGGCTGGTAGAGCAGGTGAGATGGGACATTCCAAAGAACAGCCTGAGCCAAGGCCTCGTGGTAGTAAGAATCTAGCAAGAATTGAGGAAGAATGGTGTGGGAGAGGGAAGATGAAGAGAGAGAGGGCCTGCTGGAGAGCATAGGGTCTGGAACACCAGGCTGAGGTCCTGATCAGCTTCAAGGAGTATGCAGGGAGCTGGGCTTCCAGAAAATGAACACAGCAGTTCTGCAGAGGATGGGAGGCTGGAAGCTGGGAGGTCAGGTGGGGTGGATGATATAATGCGGGTGAGAGTAATGAGGCTTGGGGCTGGAGAGGACAAGATGGGTAAACCTTCACATCAGAGTGACATCCAGGAGGAAGAATCTCCCAGGCCCTGTCTCAAGCTCTTCCTTACTCCCAGGCACTGTCTTAAGGCATCTGACATGCATCATCTCATTTAATCCTCCCTTCCTCCCTATTAACCTAGAGATTGTTTTTGTTTTTTATTCTCCTCCTCCCTCCCCGCCCTCACCCGCCCCACTCCCTCCTAACCTAGAGATTGTTACAGACGCTGAAATTGCGTTCTAAGAGGTGAAGTGATTCTTTTTCTGAAACTCACACAACTAGGAAGTGGCTGAGTCAGGACTTGAACCCAGGTCTCCCTGGATCAGAACAGGAGCTCTTAACTACAGTGGCTGAATAGCTTCTCCAAAGGCTCCCTGTGTTCTCACCGTGATCAAGTTGAGGGGCTTCCGGCTCCCTTCTACAGCCTCAGAAACCAGACACGTTCTTCTGGGAACCCTGCCCACTCCCAGGACCAAGATTGGCCTGAGGCTGCACTAAAATTCACTTAGGGTCGAGCATCCTGTTTGCTGATAAATATTAAGGAGAATTCATGACTCTTGACAGCTTTTCTCTCTTCACTCCCCAAGTCTAGGGGAGGGGTGGCAGGGGTCTGTTTCCTGGAAGTCAGGCTCATCTGGCCTGTTGGCATGGGGGTGGGACAGTGTGCACAGTGTGGGGGCAGGGGAGGGCTAAGCAGGCCTGGGTTTGAGGGCTGCTCCAGAGACCGTCACTCAAGGTGCATTCTGGAAGCATTAGACCCCAGGATGGAGCGACCAGCATGTCATCCATGTGGAATCTTAGTGGCTTTGAGGACATTCTGGAAAATGCCACTGACCAGTGTGAACAAAAGGGATGTGTTATGGGGCTGGAGGTGTGATTAGGTAGGAGGGAAACTGTTGGACCGACTCCTGCCCCCTGCTCAACACTGACCCCTCTGAGTGGTTGGAGGCAGTGCCCCAGTGCCCAGAAATCCCACCATTAGTGATTGTTTTTTATGAGAAAGAGGCGTGGAGAAGTACTGGGGCAATGTGTCAGGGAGGAATCACCACATCCCTACGGCAGTCCCAGCCAAGCCCCCAATCCCAGTGGAGACTGCACCCTGCTCAGAGCTCCCAAGCCTTACCCCACCACCTCACTCAAGTGCCCCTGAAATCCCTGCCAGACAGCTCAGCCTGGTCTGCGGTAAGGCAGGGAGGCTGGAACCATTTCTGGGCATTGTGGTCATTCCCGCTGTGTTCCTCCACCTCCTCCCTCCAGCGTTGCTCAGACCTCTGTCTTGGGAGAAAGGTTGAGATAAGAATGTCCCATGGAGTGCTGTGGGCAACAGTGGCCCTTCATGGGAACAATCTGTTGGAGCAGGGGGTCAGTTCTCTGCTGGGAATCTACCCCTTTCTGGAGGAGAAACCCATTCCACCTTAATAACTTTATTGTAATGTGAGAAACACAAAACAAAGTTTACTTTTTTGACTCTAAGCTGACATGATATTAGAAAATCTCTCGCTCTCTTTTTTTTTTTTTGGCTACTTGAGTTGTGGTCCTAAAACATAAAATCTGATGGACTGACAGAGGGTTGCTGGGGGGACAAGCGTGGGCACAATTTCCCCACCAAGACACCCTGATCTTCAGGCAGGTCTCAGGAGCTTCTAAAAATCCGCATGGCTCTCCTGAGAGTGGACAGAGGAGAGGAGAGGGTCAGAAATGAACGCTCTTCTATTTCTTGTCATTAACAAGCCAATTACTTTTGCCAAATTTTTCTGTGATCTGCCCTGATTAAGATGAATTGTGAAATTTACATCAAGCAATTATCAAAGCGGGCTGGGTCCCATCAGAGCGACCCACATCTTTCTGTGGCTGTGAATGTCATTAGGTCCTGCGCTGATCCCTGAGCCCCCATCACTGCCGCCTGATGGGGCAAAGAAACAAAAAACATTTCTTACTCTTCTGTGTTTTAACAAAAGTTTATAAAACAAAATAAATGGCGCATATGTTTTCTAA
5 -4 -4 -4 -8
-4 5 -4 -4 -8
-4 -4 5 -4 -8
-4 -4 -4 5 -8
-8 -8 -8 -8 0


Input 5:

6070 6305 6287
GTAGTAGGTCTTTGGCATTAGGAGCTTGAGCCCAGACGGCCCTAGCAGGGACCCCAGCGCCCGAGAGACCATGCAGAGGTCGCCTCTGGAAAAGGCCAGCGTTGTCTCCAAACTTTTTTTCAGCTGGACCAGACCAATTTTGAGGAAAGGATACAGACAGCGCCTGGAATTGTCAGACATATACCAAATCCCTTCTGTTGATTCTGCTGACAATCTATCTGAAAAATTGGAAAGAGAATGGGATAGAGAGCTGGCTTCAAAGAAAAATCCTAAACTCATTAATGCCCTTCGGCGATGTTTTTTCTGGAGATTTATGTTCTATGGAATCTTTTTATATTTAGGGGAAGTCACCAAAGCAGTACAGCCTCTCTTACTGGGAAGAATCATAGCTTCCTATGACCCGGATAACAAGGAGGAACGCTCTATCGCGATTTATCTAGGCATAGGCTTATGCCTTCTCTTTATTGTGAGGACACTGCTCCTACACCCAGCCATTTTTGGCCTTCATCACATTGGAATGCAGATGAGAATAGCTATGTTTAGTTTGATTTATAAGAAGACTTTAAAGCTGTCAAGCCGTGTTCTAGATAAAATAAGTATTGGACAACTTGTTAGTCTCCTTTCCAACAACCTGAACAAATTTGATGAAGGACTTGCATTGGCACATTTCGTGTGGATCGCTCCTTTGCAAGTGGCACTCCTCATGGGGCTAATCTGGGAGTTGTTACAGGCGTCTGCCTTCTGTGGACTTGGTTTCCTGATAGTCCTTGCCCTTTTTCAGGCTGGGCTAGGGAGAATGATGATGAAGTACAGAGATCAGAGAGCTGGGAAGATCAGTGAAAGACTTGTGATTACCTCAGAAATGATTGAAAATATCCAATCTGTTAAGGCATACTGCTGGGAAGAAGCAATGGAAAAAATGATTGAAAACTTAAGACAAACAGAACTGAAACTGACTCGGAAGGCAGCCTATGTGAGATACTTCAATAGCTCAGCCTTCTTCTTCTCAGGGTTCTTTGTGGTGTTTTTATCTGTGCTTCCCTATGCACTAATCAAAGGAATCATCCTCCGGAAAATATTCACCACCATCTCATTCTGCATTGTTCTGCGCATGGCGGTCACTCGGCAATTTCCCTGGGCTGTACAAACATGGTATGACTCTCTTGGAGCAATAAACAAAATACAGGATTTCTTACAAAAGCAAGAATATAAGACATTGGAATATAACTTAACGACTACAGAAGTAGTGATGGAGAATGTAACAGCCTTCTGGGAGGAGGGATTTGGGGAATTATTTGAGAAAGCAAAACAAAACAATAACAATAGAAAAACTTCTAATGGTGATGACAGCCTCTTCTTCAGTAATTTCTCACTTCTTGGTACTCCTGTCCTGAAAGATATTAATTTCAAGATAGAAAGAGGACAGTTGTTGGCGGTTGCTGGATCCACTGGAGCAGGCAAGACTTCACTTCTAATGGTGATTATGGGAGAACTGGAGCCTTCAGAGGGTAAAATTAAGCACAGTGGAAGAATTTCATTCTGTTCTCAGTTTTCCTGGATTATGCCTGGCACCATTAAAGAAAATATCATCTTTGGTGTTTCCTATGATGAATATAGATACAGAAGCGTCATCAAAGCATGCCAACTAGAAGAGGACATCTCCAAGTTTGCAGAGAAAGACAATATAGTTCTTGGAGAAGGTGGAATCACACTGAGTGGAGGTCAACGAGCAAGAATTTCTTTAGCAAGAGCAGTATACAAAGATGCTGATTTGTATTTATTAGACTCTCCTTTTGGATACCTAGATGTTTTAACAGAAAAAGAAATATTTGAAAGCTGTGTCTGTAAACTGATGGCTAACAAAACTAGGATTTTGGTCACTTCTAAAATGGAACATTTAAAGAAAGCTGACAAAATATTAATTTTGCATGAAGGTAGCAGCTATTTTTATGGGACATTTTCAGAACTCCAAAATCTACAGCCAGACTTTAGCTCAAAACTCATGGGATGTGATTCTTTCGACCAATTTAGTGCAGAAAGAAGAAATTCAATCCTAACTGAGACCTTACACCGTTTCTCATTAGAAGGAGATGCTCCTGTCTCCTGGACAGAAACAAAAAAACAATCTTTTAAACAGACTGGAGAGTTTGGGGAAAAAAGGAAGAATTCTATTCTCAATCCAATCAACTCTATACGAAAATTTTCCATTGTGCAAAAGACTCCCTTACAAATGAATGGCATCGAAGAGGATTCTGATGAGCCTTTAGAGAGAAGGCTGTCCTTAGTACCAGATTCTGAGCAGGGAGAGGCGATACTGCCTCGCATCAGCGTGATCAGCACTGGCCCCACGCTTCAGGCACGAAGGAGGCAGTCTGTCCTGAACCTGATGACACACTCAGTTAACCAAGGTCAGAACATTCACCGAAAGACAACAGCATCCACACGAAAAGTGTCACTGGCCCCTCAGGCAAACTTGACTGAACTGGATATATATTCAAGAAGGTTATCTCAAGAAACTGGCTTGGAAATAAGTGAAGAAATTAACGAAGAAGACTTAAAGGAGTGCTTTTTTGATGATATGGAGAGCATACCAGCAGTGACTACATGGAACACATACCTTCGATATATTACTGTCCACAAGAGCTTAATTTTTGTGCTAATTTGGTGCTTAGTAATTTTTCTGGCAGAGGTGGCTGCTTCTTTGGTTGTGCTGTGGCTCCTTGGAAACACTCCTCTTCAAGACAAAGGGAATAGTACTCATAGTAGAAATAACAGCTATGCAGTGATTATCACCAGCACCAGTTCGTATTATGTGTTTTACATTTACGTGGGAGTAGCCGACACTTTGCTTGCTATGGGATTCTTCAGAGGTCTACCACTGGTGCATACTCTAATCACAGTGTCGAAAATTTTACACCACAAAATGTTACATTCTGTTCTTCAAGCACCTATGTCAACCCTCAACACGTTGAAAGCAGGTGGGATTCTTAATAGATTCTCCAAAGATATAGCAATTTTGGATGACCTTCTGCCTCTTACCATATTTGACTTCATCCAGTTGTTATTAATTGTGATTGGAGCTATAGCAGTTGTCGCAGTTTTACAACCCTACATCTTTGTTGCAACAGTGCCAGTGATAGTGGCTTTTATTATGTTGAGAGCATATTTCCTCCAAACCTCACAGCAACTCAAACAACTGGAATCTGAAGGCAGGAGTCCAATTTTCACTCATCTTGTTACAAGCTTAAAAGGACTATGGACACTTCGTGCCTTCGGACGGCAGCCTTACTTTGAAACTCTGTTCCACAAAGCTCTGAATTTACATACTGCCAACTGGTTCTTGTACCTGTCAACACTGCGCTGGTTCCAAATGAGAATAGAAATGATTTTTGTCATCTTCTTCATTGCTGTTACCTTCATTTCCATTTTAACAACAGGAGAAGGAGAAGGAAGAGTTGGTATTATCCTGACTTTAGCCATGAATATCATGAGTACATTGCAGTGGGCTGTAAACTCCAGCATAGATGTGGATAGCTTGATGCGATCTGTGAGCCGAGTCTTTAAGTTCATTGACATGCCAACAGAAGGTAAACCTACCAAGTCAACCAAACCATACAAGAATGGCCAACTCTCGAAAGTTATGATTATTGAGAATTCACACGTGAAGAAAGATGACATCTGGCCCTCAGGGGGCCAAATGACTGTCAAAGATCTCACAGCAAAATACACAGAAGGTGGAAATGCCATATTAGAGAACATTTCCTTCTCAATAAGTCCTGGCCAGAGGGTGGGCCTCTTGGGAAGAACTGGATCAGGGAAGAGTACTTTGTTATCAGCTTTTTTGAGACTACTGAACACTGAAGGAGAAATCCAGATCGATGGTGTGTCTTGGGATTCAATAACTTTGCAACAGTGGAGGAAAGCCTTTGGAGTGATACCACAGAAAGTATTTATTTTTTCTGGAACATTTAGAAAAAACTTGGATCCCTATGAACAGTGGAGTGATCAAGAAATATGGAAAGTTGCAGATGAGGTTGGGCTCAGATCTGTGATAGAACAGTTTCCTGGGAAGCTTGACTTTGTCCTTGTGGATGGGGGCTGTGTCCTAAGCCATGGCCACAAGCAGTTGATGTGCTTGGCTAGATCTGTTCTCAGTAAGGCGAAGATCTTGCTGCTTGATGAACCCAGTGCTCATTTGGATCCAGTAACATACCAAATAATTAGAAGAACTCTAAAACAAGCATTTGCTGATTGCACAGTAATTCTCTGTGAACACAGGATAGAAGCAATGCTGGAATGCCAACAATTTTTGGTCATAGAAGAGAACAAAGTGCGGCAGTACGATTCCATCCAGAAACTGCTGAACGAGAGGAGCCTCTTCCGGCAAGCCATCAGCCCCTCCGACAGGGTGAAGCTCTTTCCCCACCGGAACTCAAGCAAGTGCAAGTCTAAGCCCCAGATTGCTGCTCTGAAAGAGGAGACAGAAGAAGAGGTGCAAGATACAAGGCTTTAGAGAGCAGCATAAATGTTGACATGGGACATTTGCTCATGGAATTGGAGCTCGTGGGACAGTCACCTCATGGAATTGGAGCTCGTGGAACAGTTACCTCTGCCTCAGAAAACAAGGATGAATTAAGTTTTTTTTTAAAAAAGAAACATTTGGTAAGGGGAATTGAGGACACTGATATGGGTCTTGATAAATGGCTTCCTGGCAATAGTCAAATTGTGTGAAAGGTACTTCAAATCCTTGAAGATTTACCACTTGTGTTTTGCAAGCCAGATTTTCCTGAAAACCCTTGCCATGTGCTAGTAATTGGAAAGGCAGCTCTAAATGTCAATCAGCCTAGTTGATCAGCTTATTGTCTAGTGAAACTCGTTAATTTGTAGTGTTGGAGAAGAACTGAAATCATACTTCTTAGGGTTATGATTAAGTAATGATAACTGGAAACTTCAGCGGTTTATATAAGCTTGTATTCCTTTTTCTCTCCTCTCCCCATGATGTTTAGAAACACAACTATATTGTTTGCTAAGCATTCCAACTATCTCATTTCCAAGCAAGTATTAGAATACCACAGGAACCACAAGACTGCACATCAAAATATGCCCCATTCAACATCTAGTGAGCAGTCAGGAAAGAGAACTTCCAGATCCTGGAAATCAGGGTTAGTATTGTCCAGGTCTACCAAAAATCTCAATATTTCAGATAATCACAATACATCCCTTACCTGGGAAAGGGCTGTTATAATCTTTCACAGGGGACAGGATGGTTCCCTTGATGAAGAAGTTGATATGCCTTTTCCCAACTCCAGAAAGTGACAAGCTCACAGACCTTTGAACTAGAGTTTAGCTGGAAAAGTATGTTAGTGCAAATTGTCACAGGACAGCCCTTCTTTCCACAGAAGCTCCAGGTAGAGGGTGTGTAAGTAGATAGGCCATGGGCACTGTGGGTAGACACACATGAAGTCCAAGCATTTAGATGTATAGGTTGATGGTGGTATGTTTTCAGGCTAGATGTATGTACTTCATGCTGTCTACACTAAGAGAGAATGAGAGACACACTGAAGAAGCACCAATCATGAATTAGTTTTATATGCTTCTGTTTTATAATTTTGTGAAGCAAAATTTTTTCTCTAGGAAATATTTATTTTAATAATGTTTCAAACATATATAACAATGCTGTATTTTAAAAGAATGATTATGAATTACATTTGTATAAAATAATTTTTATATTTGAAATATTGACTTTTTATGGCACTAGTATTTCTATGAAATATTATGTTAAAACTGGGACAGGGGAGAACCTAGGGTGATATTAACCAGGGGCCATGAATCACCTTTTGGTCTGGAGGGAAGCCTTGGGGCTGATGCAGTTGTTGCCCACAGCTGTATGATTCCCAGCCAGCACAGCCTCTTAGATGCAGTTCTGAAGAAGATGGTACCACCAGTCTGACTGTTTCCATCAAGGGTACACTGCCTTCTCAACTCCAAACTGACTCTTAAGAAGACTGCATTATATTTATTACTGTAAGAAAATATCACTTGTCAATAAAATCCATACATTTGTGTGAAA
AATTGGAAGCAAATGACATCACCTCAGGTCTGAGTAAAAGGGACGAGCCAAAAGCATTGACCTGGTCCTGGATATCCAGATGTCGAGTCCAACCTGAATTTAGCCGAACACAGACCTCATTGCCTCACGGAGACATCATGCAGAAGTCGCCTTTGGAGAAAGCCAGCTTTATCTCCAAACTCTTCTTCAGCTGGACCACACCAATTTTGAGGAAAGGGTACAGACACCACTTGGAGTTGTCAGACATATACCAAGCCCCTTCTGCTGATTCAGCTGACCACTTGTCTGAAAAACTAGAAAGAGAATGGGACAGAGAACAAGCTTCAAAAAAGAATCCCCAGCTTATCCACGCCCTTCGGCGATGCTTTTTCTGGAGATTCCTCTTCTATGGAATTTTGCTATACCTAGGGGAAGTCACCAAGGCTGTCCAGCCTGTCTTGCTAGGAAGAATCATAGCATCCTATGATCCAGAAAACAAGGTGGAACGTTCCATTGCCATTTACCTTGGCATAGGCTTATGCCTTCTCTTCATTGTCAGGACACTGCTTCTTCACCCAGCTATTTTTGGCCTTCATCGCATTGGAATGCAGATGAGAACAGCTATGTTTAGCTTGATTTATAAGAAGACTTTAAAGTTGTCAAGCCGCGTTCTTGATAAAATAAGTATTGGACAACTTGTTAGTCTTCTTTCCAACAACCTGAACAAATTTGATGAAGGACTTGCCTTGGCACATTTTATATGGATTGCTCCTTTACAAGTGACTCTTCTGATGGGGCTTCTCTGGGACTTGTTACAGTTCTCAGCCTTCTGTGGCCTTGGTTTACTGATAATCCTGGTTATTTTTCAAGCTATCCTAGGGAAGATGATGGTGAAGTACAGAGATCAGAGAGCTGCAAAGATCAATGAAAGACTCGTGATCACATCAGAAATTATTGATAATATCTATTCTGTTAAGGCATATTGTTGGGAATCAGCGATGGAGAAAATGATTGAAAACTTGAGAGAGGTGGAGCTGAAAATGACCCGGAAGGCGGCCTATATGAGGTTCTTCACTAGCTCTGCCTTCTTCTTTTCAGGGTTCTTTGTAGTCTTTCTATCTGTGCTTCCCTACACAGTCATCAACGGAATCGTCCTACGAAAAATATTCACAACCATTTCATTCTGCATTGTCCTACGTATGTCAGTCACACGGCAGTTCCCCACTGCCGTACAGATATGGTATGATTCTTTTGGAATGATAAGAAAAATACAGGATTTCCTGCAGAAACAAGAGTATAAAGTACTGGAGTATAACTTAATGACCACAGGCATAATCATGGAAAATGTAACAGCATTTTGGGAGGAGGGATTTGGGGAATTACTGGAGAAAGTACAACAAAGCAATGGTGACAGAAAACATTCCAGTGATGAGAACAATGTCAGTTTCAGTCATCTCTGCCTTGTGGGAAATCCTGTGCTGAAAAACATCAATTTGAATATAGAGAAAGGAGAGATGTTGGCTATTACTGGATCTACTGGATCAGGAAAGACATCACTCCTGATGTTGATTTTGGGAGAACTGGAAGCTTCAGAGGGAATTATTAAGCACAGTGGAAGAGTTTCATTCTGCTCTCAATTTTCTTGGATTATGCCGGGTACTATCAAAGAAAATATCATCTTTGGTGTTTCCTATGATGAGTACAGATATAAGAGTGTTGTCAAAGCTTGCCAACTACAGCAGGACATCACCAAGTTTGCAGAACAAGACAACACAGTTCTTGGAGAAGGTGGAGTCACACTGAGTGGAGGTCAGCGTGCAAGGATTTCTTTAGCAAGAGCAGTATATAAAGATGCTGATTTGTACCTATTAGATTCCCCTTTTGGATATCTAGATGTTTTTACTGAAGAACAAGTATTTGAAAGCTGTGTTTGTAAATTGATGGCCAACAAAACTAGGATTTTGGTTACATCTAAAATGGAACACTTAAGGAAAGCTGACAAAATACTAATTTTGCATCAGGGCAGTAGCTATTTTTATGGGACATTTTCTGAGCTACAAAGTCTACGTCCAGACTTCAGTTCGAAACTCATGGGGTATGATACTTTTGACCAGTTTACTGAGGAAAGAAGAAGTTCAATTCTAACTGAGACCTTACGCAGGTTCTCAGTAGACGATTCCTCTGCCCCGTGGAGCAAACCCAAACAGTCGTTTAGACAGACTGGAGAGGTGGGAGAAAAAAGGAAGAACTCTATTCTAAATTCATTCAGCTCTGTAAGGAAAATTTCCATTGTGCAAAAGACTCCATTATGTATCGATGGAGAGTCTGATGATCTCCAAGAAAAGAGACTGTCCCTAGTTCCGGATTCTGAACAGGGGGAGGCTGCTCTGCCGCGCAGCAACATGATCGCCACCGGCCCCACATTTCCAGGCAGAAGAAGACAGTCTGTTTTGGATCTGATGACGTTCACACCCAACTCAGGCTCCAGCAATCTTCAGAGGACCAGAACTTCTATTCGAAAAATCTCCTTAGTCCCTCAGATAAGCTTAAATGAAGTGGATGTATATTCAAGGAGATTATCGCAAGATAGCACACTGAACATCACTGAAGAAATTAACGAAGAAGATTTAAAGGAGTGTTTTCTTGATGATGTGATCAAGATACCCCCGGTGACAACATGGAACACATACCTACGATATTTTACTCTCCATAAAGGCTTACTGCTAGTGCTGATTTGGTGCGTACTGGTTTTTCTGGTTGAGGTGGCTGCTTCTTTATTTGTGTTATGGTTGCTTAAAAACAACCCTGTTAACAGTGGAAACAATGGTACTAAAATTTCCAATAGCTCCTATGTTGTGATCATCACCAGTACCAGTTTCTATTATATTTTTTACATTTACGTGGGAGTGGCTGACACTTTGCTTGCCCTGAGCCTCTTCAGAGGTTTGCCGCTGGTGCATACGTTAATCACAGCATCAAAAATTTTGCACAGGAAAATGTTACACTCCATTCTTCACGCCCCTATGTCGACCATCAGCAAGCTGAAAGCAGGTGGGATTCTTAACAGATTCTCCAAAGATATAGCAATTTTGGATGACTTTCTGCCTCTTACCATTTTTGACTTCATTCAGTTGGTGTTCATTGTGATTGGAGCTATAATAGTCGTCTCGGCATTACAACCCTACATCTTCCTAGCAACGGTGCCAGGGCTAGTAGTCTTTATTTTACTGAGGGCCTACTTCCTTCATACAGCACAGCAGCTCAAACAACTGGAATCTGAAGGCAGGAGTCCAATTTTCACCCACCTTGTGACAAGCTTAAAAGGACTCTGGACACTTCGAGCCTTCCGACGCCAGACTTACTTTGAAACTCTGTTCCACAAAGCTCTGAATTTGCACACTGCCAACTGGTTTATGTATCTGGCAACCTTGCGCTGGTTCCAAATGAGAATAGACATGATATTTGTCCTCTTCTTCATTGTTGTTACCTTCATCTCCATTTTAACAACAGGTGAAGGAGAAGGAACAGCTGGTATTATTCTAACTTTAGCTATGAATATCATGAGTACTTTGCAGTGGGCTGTGAACTCAAGCATTGATACAGATAGCTTGATGCGATCTGTGAGCAGAGTGTTTAAGTTTATTGATATACAAACAGAAGAAAGTATGTACACACAGATAATTAAAGAACTACCTAGAGAAGGATCATCTGACGTTTTAGTCATTAAGAATGAGCATGTGAAGAAAAGTGATATCTGGCCCTCTGGAGGCGAAATGGTTGTCAAAGACCTTACTGTGAAATACATGGATGATGGAAATGCCGTATTAGAGAACATTTCTTTTTCAATAAGTCCTGGACAGAGGGTGGGGCTCTTAGGAAGAACTGGATCAGGAAAAAGTACTTTGCTTTCAGCATTTTTACGAATGTTGAACATTAAAGGTGATATAGAGATTGATGGTGTCTCATGGAATTCAGTGACCTTACAAGAATGGAGGAAAGCTTTCGGAGTGATAACACAGAAAGTATTTATCTTTTCTGGAACATTCAGACAAAACCTGGATCCCAATGGAAAATGGAAAGATGAAGAAATATGGAAAGTTGCAGATGAGGTTGGACTCAAGTCTGTAATAGAGCAGTTTCCTGGACAGCTCAACTTTACCCTTGTGGATGGGGGTTATGTGCTAAGCCATGGCCATAAGCAATTAATGTGCTTGGCCCGATCAGTTCTCAGTAAGGCCAAGATCATACTGCTTGATGAGCCCAGTGCCCATCTAGACCCCATAACATACCAAGTCATTCGACGAGTTCTAAAACAAGCCTTCGCTGGTTGCACAGTCATCCTCTGTGAACACAGGATAGAAGCGATGTTGGATTGCCAGCGATTTTTGGTCATAGAAGAGAGCAATGTCTGGCAGTACGACTCCCTTCAGGCACTTCTGAGTGAGAAGAGTATCTTCCAGCAGGCCATTAGCTCCTCGGAAAAGATGAGGTTCTTCCAGGGCCGCCACTCCAGCAAGCACAAGCCTCGGACGCAAATTACTGCTCTGAAAGAGGAGACAGAAGAAGAAGTTCAAGAAACCCGTCTCTAGTGCTGGGATGCTGAGGAAGCAACTCAGTGCACTGAGTCCATTCCCAGAACCCATGCAGAATGAAAAAAGCCAGGCATTTCCCATGCTTCTAACCCCAGTGCTGGGGACACAGAGACAGGTGGATCCCTGGGGCTCTGTGGCAAGTGATCCTAGCCCACAAAGAGAGTTCCAGGCTGGGCACCTGAGGGACAATACCTGTGGATATACTCTTGCTTCCACATGCAAGTACATATACACATGCATGCACATTAGTGGACATACACACAGAAAAGCAAAGAAGAAGGAAAGAGGGAAGAAAATAGTGCAAATAATTGCAAAACGATCATGTATGGAGTCTGCTCATGGACTTAGAGGAGGTGAACTCTACTACCTGTGCCTTTGAAAGAAGGGTGAAGCCTGCGACTTGCTCTTTAAGAGACTGTTTTGGAAGAGAGTTCAAAAACGTTCATATGGGTATGGGTAACTGACTTTCCAGCAGTAGTCAAATTGTTTGAACTTCAGATAGTTGATAATGACCACTTGTGTATTGCAAGGCAGATTTTTCTGAAAACATTTGCCCCCTAATAGTAGCTGAAAAAGCAGCTATAAATGCCAACCAGGTTAGTCATTCGGCTTATTGTTCAGTACAGCTGGTTAATTTGCATTATTGAAGAACTGAAATTATAGTGCTTAGATATAGGACAAAGTAAAGAGAACTAAAAACAGTGTCTTATATAACTCAAAGCCCAACTTACTTTCCTCTAAGATATGTATTGCCTTCTATACATTGTCTGCCCCATTCCAAGCAAATGTTAGAATATTATACAAAATACTGGGTGGTATTGATTGAAAGATGCCCGACATCTGGTGATCTAGTAACCCATCAGGATTAAGGATATCCAGGTCTTGGAAATTAAGGTTAAGACCATCTAGCCTTACTACCGTACAGCTAAACATTCTTATTACCAGAATAAGACCTAGGAAAAGAACTGTTTCAGTCCCATAAAGTGGCCTGGATAATTTCCTTGATATGGAAATCGACACACTTATGTTCCCAGAAAGCAACAGATCTTTAAGACTTCTGAAGTGAAGGAAGGTTGTGTTAGTGCAAACTAGTGCAGCCCAGTGCCAGGTCCAGGAGTTAACATGTAGACAGGCCATGGACTGTGTGGGTAGATGCTCATGGAAATGTGCAGTAGTATGTTCATGTGCTCTCAGCTAGCTGTGTGTACTTCAAACTGTCTCCACAGAGTTGTTGGGGAGACACTCTGAAAAAGAATTAATTGTGAATTAGTTTTATATACTTTGTTTTATAATTTGTGATGCAAATGAAAATTTCTCTGGGAAATATTTATTTTAGTAATAATGTTTCAAACTCATATATAACAATGCTGTATTTTAAGAATGATTACATAATGACTTATATTTGTATAAAATAATTTTTATATTTGAAATGTTAACTTTTTATAGCACTAGCTATTTTAAAACAGGGGAGTGAGGAGGACAGGGATGATAAGGATCATTCAACTTCATGTTGTGAAGACGAGCTGATGTAAATCTTGTACCCATCTGTGTGGTTCTCAGACAACACATGCTCTCTTTTAATGCAGCTTTGAAGAAGATGGTACCAAAGGTTAAGACGGCCCCCTGATGGGCACATCAACTTCTGAACTGCAAACTAAGCTTTAGAGGAATGTATTATATTTATTACTGTAATAGAATATCATGTGTCAATAAAATCCTTTTATTTGTGTGAAA
AATTGGAAGCAAATGACATCACCTCAGGACTGAGTAAAAGGGAAGAGCCAAAAGCATTGAACGGGTCCTGGATATCCAGAAGTCGAGTCCAACCTGAACCTGTCCGGACACAGACCTTAGTGCACCACGGAGACATCATGCAGAAGTCGCCTCTGGAGAAAGCCAGCTTTATCTCCAAACTCTTCTTCAGCTGGACCACACCAATTTTGAGAAAAGGGTACAGACACCACTTGGAGCTGTCAGACATATACCAAGCCCCTTCTTCTGATTCAGCTGACCACCTGTCTGAAAAGCTAGAAAGAGAATGGGACAGGGAACAAGCTTCCAAAAAGAAGCCCCAGCTTATCCACGCCCTCCGGCGATGCTTTGTCTGGAGATTCGTCTTCTACGGAGTCTTGTTATACCTCGGGGAAGTCACCAAGGCTGTCCAGCCTGTCTTGCTAGGAAGAATCATAGCATCCTATGATCCAGACAACACGGAGGAGCGTTCCATTGCCATTTACCTAGGCATAGGCTTATGCCTCCTCTTCATTGTCAGGACACTGCTTCTGCACCCAGCTATTTTTGGCCTTCATCACATTGGAATGCAGATGAGAATAGCCATGTTTAGCTTGATTTATAAGAAGACTTTAAAGTTGTCAAGCCGTGTTCTTGATAAAATAAGTATTGGACAACTTATTAGTCTTCTTTCCAACAACCTGAACAAATTTGATGAAGGACTTGCCTTGGCACATTTTATATGGATTGCTCCTTTACAAGTGGTTCTTCTGATGGGGCTTCTCTGGGACTTGTTACAGTTCTCAGCCTTCTGTGGCCTTGGTTTACTGATAGTCTTGGTTATTTTTCAAGCTATCTTAGGGAAGATGATGGTGAAGTACAGAGATAAAAGAGCTGCAAAGATCAATGAAAGACTTGTGATCACATCAGAAGTTATTGACAATATCTATTCTGTTAAGGCATATTGTTGGGAATCAGCGATGGAGAAGATAATTGAAAGCTTGAGAGAGGAGGAACTGAAAATGACCCGGAGGTCAGCCTATATGAGGTTCTTCACTAGCTCTGCCTTCTTCTTTTCAGGGTTTTTTGTAGTCTTTTTATCTGTGCTTCCCTACACAGTCATCAATGGAATCGTCCTCCGAAAAATATTCACAACCATTTCATTCTGCATTGTCCTGCGTATGTCAGTCACACGGCAATTCCCCACTGCTGTACAGATATGGTATGATTCTTTGGGAATGATAAGAAAAATACAGGATTTCCTACAGACTCAAGAATATAAAGTGCTGGAGTATAACTTAATGTTCACAGGCCTAGTCATGGAGAATGTAACAGCATTTTGGGAGGAGGGATTTCAGGAATTACTGGAGAAAGTACAACTAAACAATGATGACAGAAAAACTTCCAATGGTGAGAACCACCTCAGTTTTAGTCATCTCTGTCTAGTGGGAAATCCTGTGTTGAAAAACATCAATTTGAATATAAAGAAAGGAGAGATGTTGGCTATTACTGGATCTACTGGAGCAGGAAAGACATCACTCCTGATGCTGATACTGGGAGAACTGGAAGCGTCAGAGGGAATTATTAAGCACAGTGGAAGAGTTTCATTCTCCTCTCAAATTTCTTGGATTATGCCGGGTACTATCAAAGAAAATATCATCTTTGGTGTTTCCTATGATGAGTACAGATATAAGAGTGTTGTCAAAGCTTGCCAACTACAGGAGGACATCACCAAGTTTGCAGAACAAGACAACACAGTTCTTGGAGAAGGTGGAGTCACACTCAGTGGAGGTCAACGTGCAAGAATTTCTTTAGCAAGAGCAGTATATAAAGATGCTGATTTGTACCTGTTAGATTCCCCCTTCGGATATCTAGATGTTTTAACTGAAGAACAAATATTTGAAAGTTGTGTCTGTAAATTGATGGCCAGCAAAACTAGGATTCTGGTCACATCTAAAATGGAGCAGTTAAAGAAAGCTGACAAGATACTCATTTTGCATGAGGGCAGCAGCTATTTTTATGGGACGTTTTCTGAACTACAAAGTCTACGTCCAGACTTCAGTTCCAAACTCATGGGGTATGATACTTTTGACCAGTTTACTGAGGAAAGAAGGAGTTCAATTCTAACTGAGACCTTACGCAGGTTCTCAGTGGACGATGCCTCTACCACCTGGAACAAAGCCAAACAGTCATTTAGACAGACTGGAGAGTTTGGAGAAAAAAGGAAGAACTCTATTCTAAGTTCATTCAGCTCTGTGAAGAAAATTTCCATTGTGCAAAAGACTCCATTGTCCATAGAAGGAGAATCTGATGACCTCCAAGAAAGGAGACTGTCCCTGGTTCCAGACTCTGAACATGGAGAGGCCGCTCTGCCTCGCAGCAACATGATCACCGCCGGGCCCACGTTTCCAGGCAGAAGAAGACAGTCTGTTTTGGATCTTATGACATTCACACCCAGCTCAGTCTCCAGCAGTCTCCAGAGGACCAGAGCTTCTATTCGAAAAATATCCTTAGCCCCTCGGATAAGCTTAAAGGAAGAGGATATATATTCAAGGCGATTATCGCAAGATAGCACACTGAACATCACCGAAGAAATTAATGAAGAAGATTTAAAGGAGTGTTTTTTTGATGATATGGTAAAGATCCCCACGGTGACAACATGGAACACATACCTTCGATATTTCACGCTCCACAGAGGCTTATTTGCAGTGCTGATTTGGTGCGTGCTGGTTTTTCTGGTTGAGGTGGCTGCTTCTTTATTTGTGTTGTGGTTGCTTAAAAACAACCCCGTTAATGGTGGAAACAATGGCACTAAAATTGCCAATACCTCCTATGTTGTGGTCATCACCAGTTCCAGCTTCTATTACATTTTTTACATTTACGTGGGAGTGGCTGACACTTTGCTTGCTCTGAGCCTCTTCAGAGGTTTGCCCCTGGTGCATACGTTAATCACAGCATCAAAAATTTTGCACAGGAAAATGTTACATTCTATTCTTCATGCCCCTATGTCAACCTTCAACAAGCTGAAAGCAGGTGGGATTCTTAACAGATTCTCCAAAGATATAGCAATTTTGGATGACTTTCTGCCTCTTACCATATTTGACTTCATCCAGTTGCTGTTCATTGTGGTCGGAGCAATAATAGTTGTCTCGGCTTTACAACCCTACATCTTCCTAGCAACGGTGCCAGGGCTAGCAGTCTTCATTTTACTGAGGGCATACTTCCTTCATACCTCCCAACAGCTCAAACAACTGGAATCTGAAGGCAGGAGTCCAATTTTCACGCACCTTGTTACAAGCTTAAAAGGACTGTGGACACTTCGAGCCTTCCGACGCCAGACTTACTTTGAAACCCTATTCCACAAAGCTCTGAATTTGCACACTGCCAACTGGTTTATGTATCTGGCAACCTTGCGCTGGTTCCAGATGAGAATAGACATGATTTTCGTCCTCTTCTTCATTGTTGTTACCTTCATCTCCATTTTAACAACAGGTGAAGGAGAAGGAACGACTGGTATTATTCTAACTTTAGCTATGAATATTATGAGTACTTTGCAATGGGCTGTGAACTCAAGCATTGATACAGATAGCTTGATGCGATCTGTGAGCAGAGTCTTTAAGTTTATTGATATACAAACAGAAGAAAGTATATGTACCAAGATAATGAAAGAACTACATAGTGAAGACTCACCTAATGCTTTAGTCATTAAGAATGAACATGTGAAGAAATGTGATACCTGGCCCTCTGGAGGTGAAATGGTTGTCAAAGACCTTACTGTGAAATATGTGGATGATGGGAATGCCATATTAGAGAACATTTCTTTTTCAATAAGTCCTGGCCAGAGGGTGGGGCTCTTAGGAAGAACTGGCTCAGGAAAAAGTACTTTGCTGTCAGCCTTTTTACGAATGTTGAACATTAAAGGCGAAATACAGATCGATGGTGTCTCCTGGAACTCAATGACCTTACAAGAATGGAGAAAAGCTTTTGGAGTGATAACACAGAAAGTATTTATCTTTTCTGGAACATTCAGACAAAACTTGGATCCCAATGGAAAATGGAGAGATGAAGAAATATGGAAAGTTGCAGATCAGGTTGGCCTCAAGTCTGTGATAGAGCAGTTTCCTGGACAGCTCAACTTTACCCTTGTGGATGGGGGTTATGTGCTAAGCCATGGTCACAAGCAGTTGATGTGCTTGGCCCGATCTGTTCTCAGTAAGGCCAAGATCATACTGCTTGATGAGCCTAGTGCCAATCTAGACCCCATAACATACCAAGTGATTCGACGAGTTCTAAGACAAGCCTTCGCTGGTTGCACAGTAGTCCTCTGTGAACACAGGATAGAAGCAATGTTGGACTGTCAGCGATTTTTGGTCATAGAGCAGGGCAATGTCTGGCAGTATGAATCCCTCCAGGCACTTCTGAGCGAGAAGAGTGTCTTCCAGCGAGCCCTTAGCTCCTCAGAAAAGATGAAGCTCTTCCACGGCCGGCACTCCAGCAAGCAGAAGCCTCGGACACAGATCACTGCTGTGAAAGAGGAGACGGAGGAAGAAGTGCAAGAGACCCGGCTCTAGTGCTGGGTGCTGGAGAAGCAACTCGAAAACCCATGCAAAATGAAAAGGGCAGGCAGTCCCCATGCTTCTAACCCAGTGCTGGGGACACAGGCACAGGTGGCTACTAGGGGCTCTGTGGAAAGTGATCCTAGCCCACAAAGAGAGTTCCAGGCCGGGCACCTGAAAGACAATACCTGTGGATATCCTCTCGCTTCCTTATGCAAGTTCAAACACACACACACACACACACACACACACACACACACACACACACACACACACGCACACGCACACTAATGGGCATACACACAGAAAAGCAAAGACCGAAAGAAGGAAAGAATCAGTGCAAGTGACTGCGAAGCAATCATGCATGGAGTCTGCTCATGGACTTGGAGGAGCTGAGCCCCACTACCTATGCCCGTGAAAGCAGGGTGAAGTCCAAGGCTTGCTTTTTAAGAGACTGTTTTGGAAGAGAAATCAAAACCATTCATCTGGGTATGGGTAAACTGACTTTCTAGCAGTGGTCAAATTGTTTGAAAGGGGATGGTGACCACTGAGTATTGCAAGTTTTCTGAAAACATTTGCCCTCTAGAGGTAGCTGTAAAGATAGCTATAAATGGCAACCAGGAGAGCTGTTCAGCTTATCATTCAATGCAGCTGATTAATTTGTGTTATTGAAGAACTGAAATCATAGTGCTTAGATACAGGGTAAGTAAAGAGAACTAAAACAGGGCTCACATAGCTCATAGCCCAACTTTCTTTGTAATATTTTGGCACACAGCTGTATTGCCTTCTATACATTGTTTGTCACATTCCAAGTAAGTGTTAGAATACTATACAAATACTGAGAGGTATTGAAAGTTGCCTCACTTTACATCTGGTGACCCTGTAACCTATCAGGGTTAAGAATATCCAGATCTTGGAAATTAAGATTAAGACCATCTAGCCTTACTACCATACAGCTAAACATTCTTAGCTGACCTAGGAAAAGAACTGTTACAGTCCCATGACGGGGCCAGGATAATCACCTTGATATGGAAAGTGACACACTTATGTTCCCAGAAAGCGACAGATCTTTAAGAGTTCTGAAGTGAAGGGAGGTTGTGTTAGTGCAAACTAGTGCAGCACAGCACCAGGTGCAGGAGTTAGCATGTAGAAGGCCATGGGCGCTCATGGAAATGTGCAGTGGTGTGTTCATGTGCTCTCAGCTAGCTGTGTGTACTTCATACTGTCTCCACAGAGTTGTGGAGACACTCTGAAAAAGATTTAATCATGAATTAGTTTTATATGCTTTATTTTATAATTTGTGATGCAAATGAAATTTTCTCTGAGAAATATTTATTTTAGTAGTAATGTTTCAAACTCATATATAACAATGCTGTATTTTAGAATGATTATATAATGACTTACACTTGTATAAAATAATTTTTATATTTGAAGTGTTGAATTTTCATAGCACTAGCTATTTTAGAACAGGGAGTGAGGAAGACAAGGATGATAAGGACCATTCACAACGATGTGAAGCACGGAGACTGATGTAGACCTCGGACCCATCTGTGTGGTTCTCAGTCAACACATACTCCCTTTTAATGCAGCTTTGAAGAAGATGATACCAAAAGTTAAGATGGTCCCCTTCTGGGAACATCAGCTTCTGAACTGCAAACTAAGCCTTAGATGAATGTATTGTATTTATTACTGTAATAGAATATCATGTGTCAATAAAATTCTTTTATTTGTGTG
5 -4 -4 -4 -8
-4 5 -4 -4 -8
-4 -4 5 -4 -8
-4 -4 -4 5 -8
-8 -8 -8 -8 0


*/