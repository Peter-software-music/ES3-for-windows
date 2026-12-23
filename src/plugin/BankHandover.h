// Entrega as ondas importadas (bancos de Digiwaves e ondas basicas) ao thread de audio sem travas. O que foi substituido so
// e liberado, na interface, quando o audio com certeza ja nao o usa.
//
// O audio conta uma vez ao entrar e outra ao sair de cada bloco: o contador e impar enquanto um bloco e calculado.
// Quem troca o banco publica o novo e so depois olha o contador. Se ele for par, o proximo bloco ja lera o novo; se for
// impar, basta esperar que mude.
#pragma once

#include <array>
#include <atomic>
#include <memory>
#include <vector>

#include "dsp/BasicWaves.h"

class BankHandover
{
public:
    using Bank = std::shared_ptr<const es3::DigiwaveBank>;
    using Basic = std::shared_ptr<const es3::BasicWaves>;

    // ---- interface (sempre sob a mesma trava)
    void publish (int osc, Bank next)   { replace (owners[(size_t) osc], wanted[(size_t) osc], std::move (next)); }      // vazio = ondas nativas
    void publish (Basic next)           { replace (basicOwner, basicWanted, std::move (next)); }
    void collect()
    {
        std::erase_if (retired, [this] (const Retired& r) { return r.waves == nullptr || (r.seen & 1u) == 0 || blocks.load() != r.seen; });
    }
    const Bank& owner (int osc) const { return owners[(size_t) osc]; }
    const Basic& basic() const        { return basicOwner; }
    size_t waiting() const            { return retired.size(); }

    // ---- audio
    struct Block
    {
        explicit Block (BankHandover& h) noexcept : owner (h) { owner.blocks.fetch_add (1); }
        ~Block() noexcept                                     { owner.blocks.fetch_add (1); }
        const es3::DigiwaveBank* bank (int osc) const noexcept { return owner.wanted[(size_t) osc].load(); }
        const es3::BasicWaves* basic() const noexcept          { return owner.basicWanted.load(); }
        BankHandover& owner;
        Block (const Block&) = delete;
        Block& operator= (const Block&) = delete;
    };

private:
    template <typename Waves>
    void replace (std::shared_ptr<const Waves>& now, std::atomic<const Waves*>& seenByAudio, std::shared_ptr<const Waves> next)
    {
        if (now == next) return;
        std::swap (now, next);
        seenByAudio.store (now.get());
        retired.push_back ({ std::move (next), blocks.load() });
        collect();
    }

    struct Retired { std::shared_ptr<const void> waves; unsigned seen; };
    std::array<Bank, (size_t) es3::kNumOscs> owners;
    Basic basicOwner;
    std::vector<Retired> retired;
    std::array<std::atomic<const es3::DigiwaveBank*>, (size_t) es3::kNumOscs> wanted {};
    std::atomic<const es3::BasicWaves*> basicWanted { nullptr };
    std::atomic<unsigned> blocks { 0 };
};
