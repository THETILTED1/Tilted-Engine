export module Property;

import std;
export import Variants;
import Attacks;

export namespace Tilted {

// How a variant is searched rather than how it plays. One primary template, not
// one per variant: engine choices derived from the rules, bar a few exceptions.
template <Variant V> struct Property {
    // Bulk legal generation sees pins on lines only, which a leg or a hurdle
    // escapes; a duck blocks the attack after the king steps into it.
    static constexpr bool LegalBulk =
        Ruleset<V>::Royal < 0 ||
        (!Attacks::Hobbled<Ruleset<V>::pieces> && !Ruleset<V>::Duck);
};

} // namespace Tilted
