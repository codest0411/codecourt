#include "codecourt/graph/EvidenceGraph.hpp"

#include <sstream>

namespace codecourt::graph {

namespace {

std::string escapeDot(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (char ch : text) {
        if (ch == '"') {
            out += "\\\"";
        } else if (ch == '\n' || ch == '\r') {
            out += ' ';
        } else {
            out.push_back(ch);
        }
    }
    return out;
}

}  // namespace

EvidenceGraph EvidenceGraph::build(const cases::Case& case_record,
                                   const std::vector<ranking::RankedSuspect>& suspects,
                                   const std::vector<suspects::Witness>& witnesses,
                                   const std::vector<evidence::EvidenceItem>& evidence_items) {
    EvidenceGraph g;
    g.case_id_ = case_record.case_id;
    g.crime_scene_label_ =
        case_record.crime_scene.file.empty()
            ? case_record.crime_scene.test_name
            : (case_record.crime_scene.file + ":" + std::to_string(case_record.crime_scene.line));
    g.suspects_ = suspects;
    g.witnesses_ = witnesses;
    g.evidence_items_ = evidence_items;

    g.edges_.push_back(EvidenceEdge{"case_node", "crime_scene", "crime_scene", "solid"});

    for (std::size_t i = 0; i < suspects.size(); ++i) {
        const std::string s_node = "suspect_" + std::to_string(i);
        g.edges_.push_back(EvidenceEdge{"crime_scene", s_node,
                                        "rank #" + std::to_string(suspects[i].rank), "solid"});
        for (const auto& ev : evidence_items) {
            if (ev.suspect_id == suspects[i].suspect_id) {
                g.edges_.push_back(EvidenceEdge{
                    ev.evidence_id, s_node,
                    evidence::toString(ev.polarity) + " (" + std::to_string(ev.raw_weight) + ")",
                    ev.polarity == evidence::EvidencePolarity::DEFENCE ? "dashed" : "solid"});
            }
        }
        for (std::size_t w = 0; w < witnesses.size(); ++w) {
            if (witnesses[w].related_suspect == suspects[i].suspect_id) {
                g.edges_.push_back(
                    EvidenceEdge{"witness_" + std::to_string(w), s_node, "witness", "dashed"});
            }
        }
    }

    return g;
}

std::string EvidenceGraph::toDot() const {
    std::ostringstream oss;
    oss << "digraph codecourt_evidence_graph {\n";
    oss << "  rankdir=LR;\n";
    oss << "  case_node [label=\"Case: " << escapeDot(case_id_) << "\"];\n";
    oss << "  crime_scene [label=\"Crime Scene: " << escapeDot(crime_scene_label_) << "\"];\n";

    for (std::size_t i = 0; i < suspects_.size(); ++i) {
        oss << "  suspect_" << i << " [label=\"Suspect #" << suspects_[i].rank << ": "
            << escapeDot(suspects_[i].suspect_id) << " (" << suspects_[i].heuristic_score
            << "/100)\"];\n";
    }
    for (std::size_t w = 0; w < witnesses_.size(); ++w) {
        oss << "  witness_" << w << " [label=\"Witness: " << escapeDot(witnesses_[w].witness_id)
            << "\"];\n";
    }
    for (const auto& ev : evidence_items_) {
        oss << "  \"" << escapeDot(ev.evidence_id) << "\" [label=\""
            << escapeDot(ev.evidence_id + ": " + evidence::toString(ev.polarity) + " - " +
                         ev.summary)
            << "\"];\n";
    }
    for (const auto& e : edges_) {
        oss << "  \"" << escapeDot(e.from_id) << "\" -> \"" << escapeDot(e.to_id) << "\" [label=\""
            << escapeDot(e.label) << "\", style=\"" << escapeDot(e.style) << "\"];\n";
    }
    oss << "}\n";
    return oss.str();
}

nlohmann::json EvidenceGraph::toJson() const {
    nlohmann::json edges_arr = nlohmann::json::array();
    for (const auto& e : edges_) {
        edges_arr.push_back(
            {{"from", e.from_id}, {"to", e.to_id}, {"label", e.label}, {"style", e.style}});
    }
    return nlohmann::json{{"schema_version", "1.0.0"},
                          {"case_id", case_id_},
                          {"crime_scene", crime_scene_label_},
                          {"edges", std::move(edges_arr)}};
}

}  // namespace codecourt::graph
