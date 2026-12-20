// Derived from rexplorer, MIT. See ../../THIRD_PARTY.md.
// Filesystem-backed Recent intentionally omitted; only pure ranking is ported.
use alloc::{string::String, vec::Vec};

fn lower(c: char) -> char {
    c.to_lowercase().next().unwrap_or(c)
}

fn is_sep(c: char) -> bool {
    matches!(c, '\\' | '/' | '_' | '-' | '.' | ' ')
}

/// fzf-like subsequence score; `None` unless every query char appears in order.
/// Leftmost greedy match (shortcut: not optimal alignment; upgrade if ranking feels off).
pub fn score(candidate: &str, query: &str) -> Option<i32> {
    let mut q = query.chars().map(lower).peekable();
    let mut total = 0i32;
    let mut prev: Option<usize> = None; // index of previous match
    let mut prev_char: Option<char> = None;
    for (i, c) in candidate.chars().enumerate() {
        if q.peek().copied() == Some(lower(c)) {
            q.next();
            total += 16;
            if prev_char.is_none_or(is_sep) {
                total += 8;
            }
            match prev {
                Some(p) if p + 1 == i => total += 8,
                Some(p) => total -= (i - p - 1) as i32,
                None => {}
            }
            prev = Some(i);
        }
        prev_char = Some(c);
    }
    if q.peek().is_some() {
        return None;
    }
    if query.is_empty() {
        return Some(0);
    }
    Some(total - (candidate.len() / 8) as i32)
}

pub struct Candidate {
    pub text: String,
    pub target: String,
}

pub fn rank<'a>(cands: &'a [Candidate], query: &str, limit: usize) -> Vec<(&'a Candidate, i32)> {
    let mut v: Vec<_> = cands.iter().filter_map(|c| score(&c.text, query).map(|s| (c, s))).collect();
    v.sort_by(|a, b| b.1.cmp(&a.1).then_with(|| a.0.text.cmp(&b.0.text)));
    v.truncate(limit);
    v
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn score_prefers_word_starts() {
        assert!(score("Documents", "doc") > score("dot config", "doc"));
        assert_eq!(score("xyz", "a"), None);
        let wr = score("WORK-RELATED", "wr");
        assert!(wr.is_some() && wr > score("awareness", "wr"));
    }

    #[test]
    fn rank_sorts_and_limits() {
        let c = |t: &str| Candidate { text: t.into(), target: t.into() };
        let cands = [c("a_dot_config"), c("Documents"), c("docs")];
        let r = rank(&cands, "doc", 2);
        assert_eq!(r.len(), 2);
        assert_eq!(r[0].0.text, "docs");
        assert_eq!(r[1].0.text, "Documents");
    }

}
