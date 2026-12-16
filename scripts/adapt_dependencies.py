"""Narrow API compatibility adjustments; original upstream license is retained.

The newer pinned libOTe renamed VOLE members and reordered configure arguments.
No protocol, security mode, PRG, field, or OT algorithm is replaced.
"""
from pathlib import Path
import sys
import re
r=Path(sys.argv[1])
for name in ['RsOprf.h','RsOprf.cpp']:
 p=r/'volePSI'/name
 s=p.read_text().replace('.mMultType =','.mLpnMultType =').replace('.mMalType =','.mSecurityType =')
 s=s.replace('mVoleSender.configure(mPaxos.size(), oc::SilentBaseType::Base);','mVoleSender.configure(mPaxos.size(), mVoleSender.mSecurityType, mVoleSender.mLpnMultType, oc::SilentBaseType::Base);')
 s=s.replace('mVoleRecver.configure(n, oc::SilentBaseType::Base);','mVoleRecver.configure(n, mVoleRecver.mSecurityType, mVoleRecver.mLpnMultType, oc::SilentBaseType::Base);')
 p.write_text(s)
# Delegate base-correlation setup to the pinned libOTe implementation. Regular
# noise is the configure() default. GMW still uses genuine Silent OT triples;
# the removed legacy external-import methods are deliberately disabled.
p=r/'volePSI/GMW/SilentTripleGen.h';s=p.read_text()
start=s.index('        Proto generateBaseOts(');end=s.index('        // A * C',start)
s=s[:start]+'''        Proto generateBaseOts(u64 partyIdx, oc::PRNG& prng, coproto::Socket& chl)
        {
            for (auto& sender : mSenderOT)
                co_await sender.genBaseCors(std::nullopt, prng, chl, true);
            for (auto& receiver : mRecverOT)
                co_await receiver.genBaseCors(prng, chl, true);
            mHasBase = true;
        }

'''+s[end:];p.write_text(s)
p=r/'volePSI/GMW/SilentTripleGen.cpp';s=p.read_text()
start=s.index('\tRequiredBase SilentTripleGen::requiredBaseOts()');end=s.index('#ifndef ENABLE_SSE',start)
s=s[:start]+'''    RequiredBase SilentTripleGen::requiredBaseOts()
    { throw std::runtime_error("Use native libOTe genBaseCors; legacy import disabled"); }
    void SilentTripleGen::setBaseOts(span<block>, span<std::array<block, 2>>)
    { throw std::runtime_error("Use native libOTe genBaseCors; legacy import disabled"); }

'''+s[end:];p.write_text(s)
# The pinned Baxos parallel solver shares a mutable PRNG* between workers.
# Derive independent worker PRGs BEFORE launching threads. The deterministic
# uniform-fiber corrector uses nullptr and is unaffected; RsOPPRF's randomized
# solve requires this change to avoid data races corrupting subsequent OT RNG.
p=r/'volePSI/PaxosImpl.h';s=p.read_text();start=s.index('void Baxos::implParSolve(');end=s.index('\n\ttemplate<typename ValueType>',start)
body=s[start:end]
anchor='\t\tauto routine = [&](u64 thrdIdx)\n\t\t{'
assert body.count(anchor)==1
body=body.replace(anchor,'''\t\tstd::vector<block> workerSeeds(numThreads);
        if (prng) prng->get(workerSeeds.data(), workerSeeds.size());
\t\tauto routine = [&](u64 thrdIdx)
\t\t{
            PRNG workerPrng;
            if (prng) workerPrng.SetSeed(workerSeeds[thrdIdx]);''',1)
assert body.count('paxos.encode(values, output, h, prng);')==1
body=body.replace('paxos.encode(values, output, h, prng);','paxos.encode(values, output, h, prng ? &workerPrng : nullptr);')
p.write_text(s[:start]+body+s[end:])
