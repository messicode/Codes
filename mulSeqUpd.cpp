#include <bits/stdc++.h>
#include <windows.h>
#include <psapi.h>
#include <string>
using namespace std;

// --------------------------------------------------------------------
//                   Global scoring matrix S
//   Index: 0=A,1=C,2=G,3=T,4=gap
// --------------------------------------------------------------------
static int S[5][5];

// Convert char->index
int charToIndex(char c) {
    switch(c) {
        case 'A': return 0;
        case 'C': return 1;
        case 'G': return 2;
        case 'T': return 3;
        default:  return 4; // gap or unknown
    }
}

// tripleScore => sum of pairwise
int tripleScore(int x, int y, int z) {
    // score(x,y) + score(x,z) + score(y,z)
    return S[x][y] + S[x][z] + S[y][z];
}

// Function to get the current memory usage of the process
SIZE_T getProcessMemoryUsage() {
    PROCESS_MEMORY_COUNTERS_EX pmc;
    GetProcessMemoryInfo(GetCurrentProcess(),
                         (PROCESS_MEMORY_COUNTERS*)&pmc,
                         sizeof(pmc));
    return pmc.WorkingSetSize;  // physical memory used by the process
}

// --------------------------------------------------------------------
//         We'll store the sequences + lengths globally
// --------------------------------------------------------------------
string A, B, C;
int m, n, k; // lengths of A,B,C

SIZE_T peakMemoryUsage = 0;

// We'll define a struct to hold the final alignment
struct TripleAlign {
    string A_aln;
    string B_aln;
    string C_aln;
};

// --------------------------------------------------------------------
//    O(m*n*k) space direct 3D DP fallback for small subproblems
//    (the same as your original code, with minimal changes)
// --------------------------------------------------------------------
TripleAlign direct3DAlignFull(int iStart,int iEnd, int jStart,int jEnd, int kStart,int kEnd) {
    int aLen = iEnd - iStart;
    int bLen = jEnd - jStart;
    int cLen = kEnd - kStart;

    string A_sub = A.substr(iStart,aLen);
    string B_sub = B.substr(jStart,bLen);
    string C_sub = C.substr(kStart,cLen);

    // create 3D array dp
    auto idx = [&](int x,int y,int z){
        return (x*(bLen+1)+y)*(cLen+1) + z;
    };
    vector<int> dp((aLen+1)*(bLen+1)*(cLen+1), 0);

    // Track memory
    SIZE_T currentMemUsage = getProcessMemoryUsage();
    peakMemoryUsage = max(peakMemoryUsage, currentMemUsage);

    // initialize dp for global alignment
    // Fill when x=0
    for(int y=1; y<=bLen; y++){
        int bIdx = charToIndex(B_sub[y-1]);
        dp[idx(0,y,0)] = dp[idx(0,y-1,0)] + tripleScore(4,bIdx,4);
    }
    for(int z=1; z<=cLen; z++){
        int cIdx = charToIndex(C_sub[z-1]);
        dp[idx(0,0,z)] = dp[idx(0,0,z-1)] + tripleScore(4,4,cIdx);
    }
    for(int y=1; y<=bLen; y++){
        for(int z=1; z<=cLen; z++){
            int bIdx = charToIndex(B_sub[y-1]);
            int cIdx = charToIndex(C_sub[z-1]);
            int s1 = dp[idx(0,y-1,z)] + tripleScore(4,bIdx,4);
            int s2 = dp[idx(0,y,z-1)] + tripleScore(4,4,cIdx);
            int s3 = dp[idx(0,y-1,z-1)] + tripleScore(4,bIdx,cIdx);
            dp[idx(0,y,z)] = max({s1,s2,s3});
        }
    }
    // now fill for x=1..aLen
    for(int x=1; x<=aLen; x++){
        int aIdx = charToIndex(A_sub[x-1]);
        // y=0, z=0
        dp[idx(x,0,0)] = dp[idx(x-1,0,0)] + tripleScore(aIdx,4,4);

        // fill for z>0, y=0
        for(int z=1; z<=cLen; z++){
            int cIdx = charToIndex(C_sub[z-1]);
            int val = dp[idx(x,0,z-1)] + tripleScore(aIdx,4,cIdx);
            dp[idx(x,0,z)] = val;
        }

        // fill for y>0, z=0
        for(int y=1; y<=bLen; y++){
            int bIdx = charToIndex(B_sub[y-1]);
            int val = dp[idx(x,y-1,0)] + tripleScore(aIdx,bIdx,4);
            dp[idx(x,y,0)] = val;
        }

        // fill the triple
        for(int y=1; y<=bLen; y++){
            int bIdx = charToIndex(B_sub[y-1]);
            for(int z=1; z<=cLen; z++){
                int cIdx = charToIndex(C_sub[z-1]);

                int val1 = dp[idx(x-1,y,z)]   + tripleScore(aIdx,4,4);
                int val2 = dp[idx(x,y-1,z)]   + tripleScore(4,bIdx,4);
                int val3 = dp[idx(x,y,z-1)]   + tripleScore(4,4,cIdx);
                int val4 = dp[idx(x-1,y-1,z)] + tripleScore(aIdx,bIdx,4);
                int val5 = dp[idx(x-1,y,z-1)] + tripleScore(aIdx,4,cIdx);
                int val6 = dp[idx(x,y-1,z-1)] + tripleScore(4,bIdx,cIdx);
                int val7 = dp[idx(x-1,y-1,z-1)] + tripleScore(aIdx,bIdx,cIdx);

                dp[idx(x,y,z)] = max({val1,val2,val3,val4,val5,val6,val7});
            }
        }
    }

    // track memory
    currentMemUsage = getProcessMemoryUsage();
    peakMemoryUsage = max(peakMemoryUsage, currentMemUsage);

    // backtrack
    TripleAlign res;
    int x=aLen, y=bLen, z=cLen;
    string revA, revB, revC;

    while(x>0 || y>0 || z>0){
        int cur = dp[idx(x,y,z)];
        int aIdx = (x>0)? charToIndex(A_sub[x-1]):4;
        int bIdx = (y>0)? charToIndex(B_sub[y-1]):4;
        int cIdx = (z>0)? charToIndex(C_sub[z-1]):4;

        // try (7) x-1,y-1,z-1
        if(x>0 && y>0 && z>0){
            int cand = dp[idx(x-1,y-1,z-1)] + tripleScore(aIdx,bIdx,cIdx);
            if(cand == cur){
                revA.push_back(A_sub[x-1]);
                revB.push_back(B_sub[y-1]);
                revC.push_back(C_sub[z-1]);
                x--; y--; z--;
                continue;
            }
        }
        // (1) x-1,y,z
        if(x>0){
            int cand = dp[idx(x-1,y,z)] + tripleScore(aIdx,4,4);
            if(cand == cur){
                revA.push_back(A_sub[x-1]);
                revB.push_back('-');
                revC.push_back('-');
                x--;
                continue;
            }
        }
        // (2) x,y-1,z
        if(y>0){
            int cand = dp[idx(x,y-1,z)] + tripleScore(4,bIdx,4);
            if(cand == cur){
                revA.push_back('-');
                revB.push_back(B_sub[y-1]);
                revC.push_back('-');
                y--;
                continue;
            }
        }
        // (3) x,y,z-1
        if(z>0){
            int cand = dp[idx(x,y,z-1)] + tripleScore(4,4,cIdx);
            if(cand == cur){
                revA.push_back('-');
                revB.push_back('-');
                revC.push_back(C_sub[z-1]);
                z--;
                continue;
            }
        }
        // (4) x-1,y-1,z
        if(x>0 && y>0){
            int cand = dp[idx(x-1,y-1,z)] + tripleScore(aIdx,bIdx,4);
            if(cand == cur){
                revA.push_back(A_sub[x-1]);
                revB.push_back(B_sub[y-1]);
                revC.push_back('-');
                x--; y--;
                continue;
            }
        }
        // (5) x-1,y,z-1
        if(x>0 && z>0){
            int cand = dp[idx(x-1,y,z-1)] + tripleScore(aIdx,4,cIdx);
            if(cand == cur){
                revA.push_back(A_sub[x-1]);
                revB.push_back('-');
                revC.push_back(C_sub[z-1]);
                x--; z--;
                continue;
            }
        }
        // (6) x,y-1,z-1
        if(y>0 && z>0){
            int cand = dp[idx(x,y-1,z-1)] + tripleScore(4,bIdx,cIdx);
            if(cand == cur){
                revA.push_back('-');
                revB.push_back(B_sub[y-1]);
                revC.push_back(C_sub[z-1]);
                y--; z--;
                continue;
            }
        }
        // fallback if none matched
        break;
    }

    reverse(revA.begin(), revA.end());
    reverse(revB.begin(), revB.end());
    reverse(revC.begin(), revC.end());

    res.A_aln = revA;
    res.B_aln = revB;
    res.C_aln = revC;
    return res;
}

// --------------------------------------------------------------------
//  PARTIAL EXPANSIONS FOR HIRSCHBERG 3D
//  We'll do a forward pass from kStart..kMid in O((aLen+1)*(bLen+1)) space
//  Then a backward pass from kEnd..kMid in O((aLen+1)*(bLen+1)) space
//  Return 2D arrays of best scores at each (i,j) for the plane kMid
// --------------------------------------------------------------------
inline int idx2D(int i, int j, int bLenPlus1) {
    return i*(bLenPlus1) + j;
}

// Forward slice: compute best score from (iStart,jStart,kStart)
// up to (i,j,kMid) for every i in [iStart..iEnd], j in [jStart..jEnd].
vector<int> forwardSlice3D(int iStart,int iEnd,
                           int jStart,int jEnd,
                           int kStart,int kMid) {
    int aLen = (iEnd - iStart);
    int bLen = (jEnd - jStart);
    int cSteps = (kMid - kStart);

    // We'll store dp(i,j) only for the current slice (k),
    // plus dp for the previous slice k-1
    vector<int> prev((aLen+1)*(bLen+1), 0);
    vector<int> curr((aLen+1)*(bLen+1), 0);

    // Initialize dp for k=kStart
    // effectively "0-based offsets": iOff = i - iStart, jOff = j - jStart
    // dp(0,0) = 0
    // fill out the boundary for i>0 => tripleScore( A[i-1], -, - )
    // fill out the boundary for j>0 => tripleScore( -, B[j-1], - )
    // But in a 3D global alignment, the boundary for k=0 means
    // we only have (A[i], B[j],  gap ) so we do partial sums.

    // For kStart, we assume all 0 if i=0 and j=0. We'll handle i>0 & j>0 below.
    // The loop for k from kStart+1..kMid updates everything.

    auto getDP = [&](const vector<int> &v, int i,int j){
        return v[idx2D(i,j,bLen+1)];
    };
    auto setDP = [&](vector<int> &v, int i,int j, int val){
        v[idx2D(i,j,bLen+1)] = val;
    };

    // Initialize for k=kStart (no 3rd dimension used yet).
    // We'll treat dp(i,j) as if C is all gaps up to now.
    for(int iOff=1; iOff<=aLen; iOff++){
        int aIdx = charToIndex(A[iStart + iOff - 1]);
        int oldVal = getDP(prev, iOff-1, 0);
        setDP(prev, iOff, 0, oldVal + tripleScore(aIdx, 4, 4));
    }
    for(int jOff=1; jOff<=bLen; jOff++){
        int bIdx = charToIndex(B[jStart + jOff - 1]);
        int oldVal = getDP(prev, 0, jOff-1);
        setDP(prev, 0, jOff, oldVal + tripleScore(4, bIdx, 4));
    }
    // fill interior for i>0,j>0, still c=0 => tripleScore(A[i], B[j], gap)
    for(int iOff=1; iOff<=aLen; iOff++){
        for(int jOff=1; jOff<=bLen; jOff++){
            int aIdx = charToIndex(A[iStart + iOff - 1]);
            int bIdx = charToIndex(B[jStart + jOff - 1]);

            int val1 = getDP(prev, iOff-1,jOff  ) + tripleScore(aIdx,4,4);
            int val2 = getDP(prev, iOff,jOff-1  ) + tripleScore(4,bIdx,4);
            int val3 = getDP(prev, iOff-1,jOff-1) + tripleScore(aIdx,bIdx,4);
            int best = max({val1, val2, val3});
            setDP(prev, iOff, jOff, best);
        }
    }

    // Now proceed kStart+1..kMid
    for(int step=1; step<=cSteps; step++){
        int cPos = kStart + step - 1; // the actual index for C
        int cIdx = charToIndex(C[cPos]);

        // swap prev <-> curr
        curr.assign(curr.size(), 0);

        // dp(0,0): building on dp(0,0) + tripleScore('-', '-', C[step-1]) ...
        // But for 3D global, that means if i=0 and j=0, we only have (gap,gap,C).
        // Let's fill it carefully:

        // For iOff=0, jOff=0
        {
            // previous = dp at step-1 => tripleScore('-', '-', C-1)
            int oldVal = getDP(prev, 0, 0);
            setDP(curr, 0, 0, oldVal + tripleScore(4,4,cIdx));
        }

        // fill i>0, j=0
        for(int iOff=1; iOff<=aLen; iOff++){
            int aIdx = charToIndex(A[iStart + iOff - 1]);
            // possible transitions:
            //   from dp(prev,iOff-1,0) + tripleScore(aIdx,'-', '-')  // C is new
            //   from dp(prev,iOff,0)   + tripleScore('-', '-', cIdx)
            //   from dp(prev,iOff-1,0) + tripleScore(aIdx, '-', cIdx)
            // etc. We must consider all 7 in 3D, but here we only store 2D slices,
            // meaning the third dimension is step vs step-1 in partial expansions.

            // We'll systematically check those 3 relevant updates:
            int val1 = getDP(curr, iOff-1, 0)     + tripleScore(aIdx,4,4);   // (x-1,y, same k)
            int val2 = getDP(prev, iOff,   0)     + tripleScore(4,4,cIdx);   // (same x,y, k-1)
            int val3 = getDP(prev, iOff-1, 0)     + tripleScore(aIdx,4,cIdx);// (x-1,y, k-1)
            int best = max({val1,val2,val3});
            setDP(curr, iOff, 0, best);
        }
        // fill i=0, j>0
        for(int jOff=1; jOff<=bLen; jOff++){
            int bIdx = charToIndex(B[jStart + jOff - 1]);
            int val1 = getDP(curr, 0, jOff-1)     + tripleScore(4,bIdx,4);
            int val2 = getDP(prev, 0, jOff)       + tripleScore(4,4,cIdx);
            int val3 = getDP(prev, 0, jOff-1)     + tripleScore(4,bIdx,cIdx);
            int best = max({val1,val2,val3});
            setDP(curr, 0, jOff, best);
        }

        // interior i>0,j>0
        for(int iOff=1; iOff<=aLen; iOff++){
            int aIdx = charToIndex(A[iStart + iOff - 1]);
            for(int jOff=1; jOff<=bLen; jOff++){
                int bIdx = charToIndex(B[jStart + jOff - 1]);

                // 7 possible transitions in a 3D alignment:
                int val1 = getDP(prev, iOff,   jOff)   + tripleScore(4,4,cIdx); // (x,y,k-1)
                int val2 = getDP(curr, iOff-1, jOff)   + tripleScore(aIdx,4,4); // (x-1,y,k)
                int val3 = getDP(curr, iOff,   jOff-1) + tripleScore(4,bIdx,4); // (x,y-1,k)
                int val4 = getDP(prev, iOff-1, jOff)   + tripleScore(aIdx,4,cIdx);
                int val5 = getDP(prev, iOff,   jOff-1) + tripleScore(4,bIdx,cIdx);
                int val6 = getDP(curr, iOff-1, jOff-1) + tripleScore(aIdx,bIdx,4);
                int val7 = getDP(prev, iOff-1, jOff-1) + tripleScore(aIdx,bIdx,cIdx);

                int best = max({val1,val2,val3,val4,val5,val6,val7});
                setDP(curr, iOff, jOff, best);
            }
        }
        prev.swap(curr);
    }

    // now "prev" holds the best scores at plane kMid for i in [0..aLen], j in [0..bLen].
    return prev; // 2D array of size (aLen+1)*(bLen+1)
}

// Backward slice: compute best score from (iEnd,jEnd,kEnd) backward to (i,j,kMid)
// then we combine to find best crossing.
vector<int> backwardSlice3D(int iStart,int iEnd,
                            int jStart,int jEnd,
                            int kMid,int kEnd) {
    // same approach as forwardSlice but we go from kEnd..kMid in reverse
    // We'll do 2D partial expansions from big i/j down to small i/j
    // and store the best alignment cost from (i,j,kMid) to (iEnd,jEnd,kEnd).

    int aLen = (iEnd - iStart);
    int bLen = (jEnd - jStart);
    int cSteps = (kEnd - kMid);

    // We'll store dp in 2D for each step in reverse
    vector<int> prev((aLen+1)*(bLen+1), 0);
    vector<int> curr((aLen+1)*(bLen+1), 0);

    auto getDP = [&](const vector<int> &v, int i,int j){
        return v[idx2D(i,j,bLen+1)];
    };
    auto setDP = [&](vector<int> &v, int i,int j, int val){
        v[idx2D(i,j,bLen+1)] = val;
    };

    // initialize at kEnd => if i=aLen & j=bLen => dp=0
    // if i=aLen-1 => tripleScore( A[iEnd-1], '-', '-' ), etc.

    // For kEnd, treat iOff=aLen => no chars left in A, jOff=bLen => no chars in B
    // We fill from bottom-right corner outward.

    // We'll fill for iOff from aLen-1..0, jOff from bLen..0

    // The standard approach for global alignment backwards:
    // dp(aLen,bLen)=0

    // fill row iOff=aLen, jOff in [bLen-1..0]
    for(int jOff=bLen-1; jOff>=0; jOff--){
        // we want dp(aLen,jOff) = dp(aLen,jOff+1) + tripleScore('-', B_sub, '-')
        // but we must handle only c=gap as well, i.e.  tripleScore(4,bIdx,4).
        int bIdx = charToIndex(B[jStart + jOff]);
        int oldVal = getDP(prev, aLen, jOff+1);
        setDP(prev, aLen, jOff, oldVal + tripleScore(4, bIdx, 4));
    }
    // fill col jOff=bLen, iOff in [aLen-1..0]
    for(int iOff=aLen-1; iOff>=0; iOff--){
        int aIdx = charToIndex(A[iStart + iOff]);
        int oldVal = getDP(prev, iOff+1, bLen);
        setDP(prev, iOff, bLen, oldVal + tripleScore(aIdx,4,4));
    }
    // fill interior
    for(int iOff=aLen-1; iOff>=0; iOff--){
        int aIdx = charToIndex(A[iStart + iOff]);
        for(int jOff=bLen-1; jOff>=0; jOff--){
            int bIdx = charToIndex(B[jStart + jOff]);

            int val1 = getDP(prev, iOff,   jOff+1) + tripleScore(4,bIdx,4);
            int val2 = getDP(prev, iOff+1, jOff)   + tripleScore(aIdx,4,4);
            int val3 = getDP(prev, iOff+1, jOff+1) + tripleScore(aIdx,bIdx,4);
            int best = max({val1,val2,val3});
            setDP(prev, iOff, jOff, best);
        }
    }

    // now proceed from kEnd-1..kMid
    for(int step=1; step<=cSteps; step++){
        int cPos = kEnd - step; // we go backward in C
        int cIdx = charToIndex(C[cPos]);
        curr.assign(curr.size(), 0);

        // dp(aLen,bLen) from dp.prev => tripleScore('-', '-', cIdx)
        setDP(curr, aLen, bLen, getDP(prev,aLen,bLen) + tripleScore(4,4,cIdx));

        // fill iOff=aLen down to 0, jOff=bLen down to 0
        // boundary iOff=aLen, jOff in [bLen-1..0]
        for(int jOff=bLen-1; jOff>=0; jOff--){
            int bIdx = charToIndex(B[jStart + jOff]);
            int val1 = getDP(curr,aLen,jOff+1)   + tripleScore(4,bIdx,4);
            int val2 = getDP(prev,aLen,jOff)     + tripleScore(4,4,cIdx);
            int val3 = getDP(prev,aLen,jOff+1)   + tripleScore(4,bIdx,cIdx);
            int best = max({val1,val2,val3});
            setDP(curr,aLen,jOff,best);
        }
        // boundary jOff=bLen, iOff in [aLen-1..0]
        for(int iOff=aLen-1; iOff>=0; iOff--){
            int aIdx = charToIndex(A[iStart + iOff]);
            int val1 = getDP(curr,iOff+1,bLen)   + tripleScore(aIdx,4,4);
            int val2 = getDP(prev,iOff,bLen)     + tripleScore(4,4,cIdx);
            int val3 = getDP(prev,iOff+1,bLen)   + tripleScore(aIdx,4,cIdx);
            int best = max({val1,val2,val3});
            setDP(curr,iOff,bLen,best);
        }
        // interior
        for(int iOff=aLen-1; iOff>=0; iOff--){
            int aIdx = charToIndex(A[iStart + iOff]);
            for(int jOff=bLen-1; jOff>=0; jOff--){
                int bIdx = charToIndex(B[jStart + jOff]);

                int val1 = getDP(prev,iOff,   jOff)   + tripleScore(4,4,cIdx);
                int val2 = getDP(curr,iOff+1, jOff)   + tripleScore(aIdx,4,4);
                int val3 = getDP(curr,iOff,   jOff+1) + tripleScore(4,bIdx,4);
                int val4 = getDP(prev,iOff+1, jOff)   + tripleScore(aIdx,4,cIdx);
                int val5 = getDP(prev,iOff,   jOff+1) + tripleScore(4,bIdx,cIdx);
                int val6 = getDP(curr,iOff+1, jOff+1) + tripleScore(aIdx,bIdx,4);
                int val7 = getDP(prev,iOff+1, jOff+1) + tripleScore(aIdx,bIdx,cIdx);

                int best = max({val1,val2,val3,val4,val5,val6,val7});
                setDP(curr,iOff,jOff,best);
            }
        }
        prev.swap(curr);
    }

    return prev; // best from plane kMid to (iEnd,jEnd,kEnd)
}

// --------------------------------------------------------------------
//  Recursive align3D with Hirschberg approach in k dimension
// --------------------------------------------------------------------
TripleAlign align3D(int iStart,int iEnd, int jStart,int jEnd, int kStart,int kEnd) {
    int aLen = iEnd - iStart;
    int bLen = jEnd - jStart;
    int cLen = kEnd - kStart;

    // base case: if any dimension is 0 => just fill with gaps
    if(aLen==0 || bLen==0 || cLen==0) {
        TripleAlign out;
        int L = max({aLen,bLen,cLen});
        int ia=0, ib=0, ic=0;
        while(ia<aLen || ib<bLen || ic<cLen){
            char ca = (ia<aLen) ? A[iStart+ia] : '-';
            char cb = (ib<bLen) ? B[jStart+ib] : '-';
            char cc = (ic<cLen) ? C[kStart+ic] : '-';
            out.A_aln.push_back(ca);
            out.B_aln.push_back(cb);
            out.C_aln.push_back(cc);
            if(ia<aLen) ia++;
            if(ib<bLen) ib++;
            if(ic<cLen) ic++;
        }
        return out;
    }
    // fallback if dimension is small
    if(aLen<=1 || bLen<=1 || cLen<=1){
        return direct3DAlignFull(iStart,iEnd, jStart,jEnd, kStart,kEnd);
    }

    // Hirschberg in k dimension:
    int kMid = (kStart + kEnd)/2; // middle plane along C

    // 1) Forward partial expansions up to kMid
    vector<int> fwd = forwardSlice3D(iStart,iEnd, jStart,jEnd, kStart,kMid);

    // 2) Backward partial expansions from kEnd down to kMid
    vector<int> bwd = backwardSlice3D(iStart,iEnd, jStart,jEnd, kMid,kEnd);

    // 3) Find best crossing (i*, j*) on plane kMid
    //    i in [0..aLen], j in [0..bLen]
    int aLenAll = (iEnd - iStart);
    int bLenAll = (jEnd - jStart);

    int bestVal = INT_MIN;
    int bestI = 0;
    int bestJ = 0;

    auto get2D = [&](const vector<int> &v, int i, int j){
        return v[idx2D(i,j,bLenAll+1)];
    };

    for(int iOff=0; iOff<=aLenAll; iOff++){
        for(int jOff=0; jOff<=bLenAll; jOff++){
            int val = get2D(fwd,iOff,jOff) + get2D(bwd,iOff,jOff);
            if(val>bestVal){
                bestVal = val;
                bestI = iOff;
                bestJ = jOff;
            }
        }
    }

    // best crossing is (iStart+bestI, jStart+bestJ, kMid).
    int crossI = iStart + bestI;
    int crossJ = jStart + bestJ;
    int crossK = kMid;

    // we might also check if there's a diagonal crossing into kMid+1 if needed
    // but for simplicity, let's assume we handle that “middle edge” similarly
    // or treat it inside the recursion.  Typically you might check (iOff+1,jOff+1)
    // if that improves the transition. We skip that detail here.

    // 4) Recurse left block
    TripleAlign leftAln = align3D(iStart, crossI, jStart, crossJ, kStart, crossK);

    // 5) Recurse right block
    TripleAlign rightAln = align3D(crossI, iEnd, crossJ, jEnd, crossK, kEnd);

    // 6) Merge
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

    // get alignment
    TripleAlign ans = align3D(0,m, 0,n, 0,k);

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

        // triple perfect match => all same letter (not gap)
        if(ans.A_aln[i] != '-' &&
           ans.A_aln[i] == ans.B_aln[i] &&
           ans.B_aln[i] == ans.C_aln[i]){
            perfectCols++;
        }
    }

    // measure end time
    auto endTime = high_resolution_clock::now();
    double elapsedSec = duration<double>(endTime - startTime).count();

    // output some stats
    cout << "Optimal Alignment Score: " << totalScore << "\n";
    cout << "Alignment Length: " << alnLen << "\n";
    cout << "Perfect Triple Matches: " << perfectCols << "\n";
    cout << fixed << setprecision(3);
    cout << "Running Time (s): " << elapsedSec << "sec\n";
    cout << "Peak Memory Usage: " << peakMemoryUsage / (1024.0 * 1024.0) << " MB" << endl;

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



11:21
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