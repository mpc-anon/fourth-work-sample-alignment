#include "primitives.h"
#include <memory>

struct RotMaterial {
    std::vector<std::array<block, 2>> pairs;
    oc::BitVector choices;
    Blocks chosen;
    double seconds = 0;
};
struct LastResult {
    Blocks values;
    Stats stats;
};

// role mode directory public-sizes port threads cap [profile]
int main(int argc, char **argv) {
    try {
        if (argc != 8 && argc != 9)
            throw std::runtime_error(
                "role mode directory sizes port threads cap [profile] required");
        int role = std::stoi(argv[1]);
        std::string mode = argv[2], dir = argv[3];
        std::vector<u64> ns;
        std::stringstream ss(argv[4]);
        for (std::string v; std::getline(ss, v, ',');)
            ns.push_back(std::stoull(v));
        int m = ns.size(), port = std::stoi(argv[5]);
        u64 threads = std::stoull(argv[6]), cap = std::stoull(argv[7]);
        std::string profile = argc == 9 ? argv[8] : "baseline";
        if (profile != "baseline" && profile != "parallel" && profile != "precomputed" &&
            profile != "optimized")
            throw std::runtime_error("invalid profile");
        if (m < 3 || m > 32 || role < 1 || role > m || !threads || !cap ||
            (mode != "intersection" && mode != "difference"))
            throw std::runtime_error("invalid parameters");
        bool overlap = profile != "baseline",
             precompute = profile == "precomputed" || profile == "optimized",
             optimized = profile == "optimized";
        auto own = load(dir + "/P" + std::to_string(role) + ".txt");
        if (own.size() != ns[role - 1])
            throw std::runtime_error("size mismatch");
        PRNG prng(oc::sysRandomSeed());
        Stats stats{mode, role};
        auto total = Clock::now();
        std::vector<std::unique_ptr<Socket>> channels(m + 1);
        int edge = 0;
        for (int a = 1; a <= m; ++a)
            for (int b = a + 1; b <= m; ++b, ++edge) {
                bool needed = !optimized || a == 1 || a == 2;
                if (needed && (role == a || role == b))
                    channels[role == a ? b : a] =
                        std::make_unique<Socket>(connect(port + edge, role == a));
            }
        auto ch = [&](int peer) -> Socket & { return *channels.at(peer); };
        std::unique_ptr<Socket> rotChannel;
        if (precompute && mode == "difference" && (role == 1 || role == m))
            rotChannel = std::make_unique<Socket>(connect(port + edge, role == 1));
        stats.phase("connect", total);
        auto core = Clock::now(), t = Clock::now();
        const u64 n = ns[0];
        const block lastSeed = prng.get();

        // Independent branches have separate sockets, PRNGs, results and counters.
        auto lastPredicate = [&, lastSeed]() -> LastResult {
            LastResult out{Blocks(n, oc::ZeroBlock), Stats{mode, role}};
            if (role != 1 && role != m)
                return out;
            PRNG local(lastSeed);
            Socket &s = ch(role == 1 ? m : 1);
            auto started = Clock::now();
            if (mode == "intersection") {
                out.values = bopprf(role == m, s, own, n, ns[m - 1], local, threads, cap,
                                    "fourth-last-membership", out.stats, optimized);
                out.stats.phase("last_bopprf", started);
                return out;
            }
            // Fresh random-choice ROT can run before the private membership bits exist.
            // A separate channel prevents concurrent protocols from interleaving frames.
            std::future<RotMaterial> prepared;
            if (precompute && n) {
                const block rotSeed = local.get();
                prepared = std::async(std::launch::async, [&, rotSeed]() {
                    PRNG rotPrng(rotSeed);
                    RotMaterial r;
                    auto began = Clock::now();
                    if (role == m) {
                        r.pairs.resize(n);
                        oc::IknpOtExtSender ot;
                        macoro::sync_wait(ot.genBaseOts(rotPrng, *rotChannel));
                        macoro::sync_wait(ot.send(r.pairs, rotPrng, *rotChannel));
                    } else {
                        r.choices.resize(n);
                        for (u64 k = 0; k < n; ++k)
                            r.choices[k] = rotPrng.get<oc::u8>() & 1;
                        r.chosen.resize(n);
                        oc::IknpOtExtReceiver ot;
                        macoro::sync_wait(ot.genBaseOts(rotPrng, *rotChannel));
                        macoro::sync_wait(ot.receive(r.choices, r.chosen, rotPrng, *rotChannel));
                    }
                    r.seconds = std::chrono::duration<double>(Clock::now() - began).count();
                    return r;
                });
            }
            auto bits =
                bsspmt(role == m, s, own, n, ns[m - 1], local, threads, cap, out.stats, optimized);
            out.stats.phase("last_bssPMT", started);
            started = Clock::now();
            if (n && precompute) {
                auto ready = prepared.get();
                out.stats.phases.emplace_back("rot_preprocessing", ready.seconds);
                // d=c XOR e1 hides e1. Sender selects r[e0 XOR d], receiver holds r[c].
                // These are equal precisely when e0 XOR e1=0, except random collisions.
                oc::BitVector delta(n);
                if (role == 1) {
                    delta = ready.choices;
                    delta ^= bits;
                    tx(s, delta);
                    macoro::sync_wait(s.flush());
                    out.values = std::move(ready.chosen);
                } else {
                    rx(s, delta);
                    for (u64 k = 0; k < n; ++k)
                        out.values[k] = ready.pairs[k][int(bits[k]) ^ int(delta[k])];
                }
                out.stats.phase("rot_ready_wait_and_correction", started);
            } else if (n) {
                if (role == m) {
                    oc::IknpOtExtSender ot;
                    std::vector<std::array<block, 2>> pair(n);
                    macoro::sync_wait(ot.genBaseOts(local, s));
                    macoro::sync_wait(ot.send(pair, local, s));
                    for (u64 k = 0; k < n; ++k)
                        out.values[k] = pair[k][bits[k]];
                } else {
                    oc::IknpOtExtReceiver ot;
                    macoro::sync_wait(ot.genBaseOts(local, s));
                    macoro::sync_wait(ot.receive(bits, out.values, local, s));
                }
                out.stats.phase("last_ROT", started);
            }
            return out;
        };
        std::future<LastResult> lastTask;
        if (overlap && (role == 1 || role == m))
            lastTask = std::async(std::launch::async, lastPredicate);

        block hashseed, columnSalt;
        if (role == 1) {
            hashseed = prng.get();
            columnSalt = prng.get();
            for (int i = 2; i < m; ++i) {
                tx(ch(i), hashseed);
                tx(ch(i), columnSalt);
            }
        } else if (role < m) {
            rx(ch(1), hashseed);
            rx(ch(1), columnSalt);
        }
        Blocks labels;
        u64 okvsBytes = 0;
        if (role < m) {
            u64 maxn = *std::max_element(ns.begin(), ns.end() - 1);
            Okvs okvs(maxn, threads, hashseed, columnSalt);
            Blocks d(okvs.size());
            okvsBytes = d.size() * 16;
            if (role == 1) {
                labels.resize(n);
                for (auto &x : labels)
                    x = prng.get();
                d = okvs.encode(own, labels, prng);
                for (int i = 3; i < m; ++i) {
                    block seed = prng.get();
                    PRNG g(seed);
                    Blocks share(d.size());
                    g.get(share.data(), share.size());
                    for (u64 j = 0; j < d.size(); ++j)
                        d[j] = d[j] ^ share[j];
                    tx(ch(i), seed);
                }
                sendblocks(ch(2), d);
                stats.phase("offline_local", t);
            } else if (role == 2) {
                recvblocks(ch(1), d);
                stats.phase("offline_local", t);
                auto refreshStart = Clock::now();
                d = okvs.refresh(own, d, prng);
                for (int i = 3; i < m; ++i) {
                    Blocks fresh(d.size());
                    recvblocks(ch(i), fresh);
                    for (u64 j = 0; j < d.size(); ++j)
                        d[j] = d[j] ^ fresh[j];
                }
                labels = okvs.decode(own, d);
                stats.phase("refresh_aggregate_local", refreshStart);
                std::set<std::string> seen;
                for (auto x : labels)
                    if (!seen.insert(hex(x)).second)
                        throw std::runtime_error("duplicate pivot label; abort");
            } else {
                block seed;
                rx(ch(1), seed);
                PRNG g(seed);
                g.get(d.data(), d.size());
                stats.phase("offline_local", t);
                auto refreshStart = Clock::now();
                auto fresh = okvs.refresh(own, d, prng);
                sendblocks(ch(2), fresh);
                stats.phase("refresh_aggregate_local", refreshStart);
            }
        }
        stats.phase("correlated_okvs", t);
        t = Clock::now();
        Blocks residual(n, oc::ZeroBlock), last(n, oc::ZeroBlock);
        if (role == 1 || role == 2)
            residual = bopprf(role == 2, ch(role == 1 ? 2 : 1), labels, n, ns[1], prng, threads,
                              cap, "fourth-label-membership", stats, optimized);
        stats.phase("label_bopprf", t);
        t = Clock::now();
        if (role == 1 || role == m) {
            auto out = overlap ? lastTask.get() : lastPredicate();
            last = std::move(out.values);
            stats.entries += out.stats.entries;
            stats.calls += out.stats.calls;
            stats.phases.insert(stats.phases.end(), out.stats.phases.begin(),
                                out.stats.phases.end());
        }
        stats.phase("last_branch_join", t);
        t = Clock::now();
        // The secure output boundary is unchanged by scheduling or ROT preprocessing.
        if (role == m)
            sendblocks(ch(2), last);
        if (role == 2)
            recvblocks(ch(m), last);
        u64 outputs = 0;
        if (role == 1 || role == 2) {
            for (u64 k = 0; k < n; ++k)
                residual[k] = residual[k] ^ last[k];
            oc::BitVector result(n);
            if (n) {
                auto circuit = isZeroCircuit(128);
                Gmw g;
                g.init(n, circuit, threads, role - 1, prng.get());
                g.setInput<block>(0, oc::MatrixView<block>(residual.data(), n, 1));
                macoro::sync_wait(g.run(ch(role == 1 ? 2 : 1)));
                auto bytes = g.getOutputView(0);
                std::copy(bytes.begin(), bytes.begin() + result.sizeBytes(), result.data());
                if (role == 2) {
                    tx(ch(1), result);
                    macoro::sync_wait(ch(1).flush());
                } else {
                    oc::BitVector other(n);
                    rx(ch(2), other);
                    result ^= other;
                }
            }
            if (role == 1) {
                std::ofstream f(dir + "/output.txt");
                for (u64 k = 0; k < n; ++k)
                    if (result[k]) {
                        f << hex(own[k]) << '\n';
                        ++outputs;
                    }
            }
        }
        stats.phase("secure_reconstruction", t);
        int done = 1;
        if (role == 1) {
            for (int i = 2; i <= m; ++i)
                rx(ch(i), done);
            for (int i = 2; i <= m; ++i)
                tx(ch(i), done);
        } else {
            tx(ch(1), done);
            rx(ch(1), done);
        }
        u64 sent = 0, received = 0, connectionCount = 0;
        for (auto &s : channels)
            if (s) {
                macoro::sync_wait(s->flush());
                sent += s->bytesSent();
                received += s->bytesReceived();
                ++connectionCount;
            }
        if (rotChannel) {
            macoro::sync_wait(rotChannel->flush());
            sent += rotChannel->bytesSent();
            received += rotChannel->bytesReceived();
            ++connectionCount;
        }
        struct rusage usage;
        getrusage(RUSAGE_SELF, &usage);
        std::ofstream f(dir + "/P" + std::to_string(role) + ".json");
        f << std::setprecision(12) << "{\"role\":" << role << ",\"mode\":\"" << mode
          << "\",\"profile\":\"" << profile
          << "\",\"core_seconds\":" << std::chrono::duration<double>(Clock::now() - core).count()
          << ",\"total_seconds\":" << std::chrono::duration<double>(Clock::now() - total).count()
          << ",\"sent_bytes\":" << sent << ",\"received_bytes\":" << received
          << ",\"connection_count\":" << connectionCount << ",\"peak_rss_kib\":" << usage.ru_maxrss
          << ",\"program_entries\":" << stats.entries << ",\"opprf_calls\":" << stats.calls
          << ",\"okvs_vector_bytes\":" << okvsBytes << ",\"phases\":{";
        for (u64 j = 0; j < stats.phases.size(); ++j) {
            if (j)
                f << ',';
            f << '\"' << stats.phases[j].first << "\":" << stats.phases[j].second;
        }
        f << "}";
        if (role == 1)
            f << ",\"output_count\":" << outputs;
        f << "}\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
