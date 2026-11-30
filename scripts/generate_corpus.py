#!/usr/bin/env python3
import os
import sys
import random
import argparse

# Common English vocabulary pool representing natural text distributions
BASE_WORDS = [
    "the", "be", "to", "of", "and", "a", "in", "that", "have", "i",
    "it", "for", "not", "on", "with", "he", "as", "you", "do", "at",
    "this", "but", "his", "by", "from", "they", "we", "say", "her", "she",
    "or", "an", "will", "my", "one", "all", "would", "there", "their", "what",
    "so", "up", "out", "if", "about", "who", "get", "which", "go", "me",
    "when", "make", "can", "like", "time", "no", "just", "him", "know", "take",
    "people", "into", "year", "your", "good", "some", "could", "them", "see", "other",
    "than", "then", "now", "look", "only", "come", "its", "over", "think", "also",
    "back", "after", "use", "two", "how", "our", "work", "first", "well", "way",
    "even", "new", "want", "because", "any", "these", "give", "day", "most", "us",
    "parallel", "distributed", "computing", "process", "memory", "mpi", "network",
    "thread", "cluster", "performance", "speedup", "efficiency", "algorithm", "data",
    "execution", "benchmark", "corpus", "system", "processor", "scaling", "reduction",
    "pipeline", "communication", "bandwidth", "latency", "message", "frequency", "buffer"
]

def parse_size(size_str):
    size_str = size_str.strip().upper()
    units = [("GB", 1024 * 1024 * 1024), ("MB", 1024 * 1024), ("KB", 1024), ("B", 1)]
    for unit, multiplier in units:
        if size_str.endswith(unit):
            num = float(size_str[:-len(unit)].strip())
            return int(num * multiplier)
    return int(size_str)

def generate_corpus(output_path, target_bytes, seed=42):
    random.seed(seed)
    os.makedirs(os.path.dirname(os.path.abspath(output_path)), exist_ok=True)

    # Assign Zipfian-like weights: weight(i) = 1 / (i + 1)^1.07
    num_words = len(BASE_WORDS)
    weights = [1.0 / ((i + 1) ** 1.07) for i in range(num_words)]

    total_written = 0
    buffer_target = 4 * 1024 * 1024  # 4 MB writing buffer
    line_words = []

    print(f"Generating synthetic corpus: {output_path} ({target_bytes:,} bytes)...")

    with open(output_path, "w", encoding="utf-8") as f:
        while total_written < target_bytes:
            batch_words = random.choices(BASE_WORDS, weights=weights, k=50000)
            
            # Format text with natural sentence structure and punctuation
            lines = []
            cur_line = []
            for w in batch_words:
                cur_line.append(w)
                if len(cur_line) >= random.randint(8, 18):
                    # Add punctuation at end of sentence
                    sentence = " ".join(cur_line).capitalize() + random.choice([".", "!", "?", ","]) + "\n"
                    lines.append(sentence)
                    cur_line = []

            if cur_line:
                lines.append(" ".join(cur_line) + ".\n")

            text_chunk = "".join(lines)
            chunk_bytes = len(text_chunk.encode("utf-8"))

            if total_written + chunk_bytes > target_bytes:
                # Slice down to target byte boundary safely at word delimiter
                remaining = target_bytes - total_written
                sliced = text_chunk.encode("utf-8")[:remaining].decode("utf-8", errors="ignore")
                f.write(sliced)
                total_written += len(sliced.encode("utf-8"))
                break

            f.write(text_chunk)
            total_written += chunk_bytes
            print(f"  Progress: {total_written:,} / {target_bytes:,} bytes ({(total_written / target_bytes) * 100:.1f}%)", end="\r")

    print(f"\nCorpus successfully generated: {output_path} ({os.path.getsize(output_path):,} bytes)")

def main():
    parser = argparse.ArgumentParser(description="Generate synthetic text corpus with Zipfian word distribution.")
    parser.add_argument("--size", type=str, default="50MB", help="Target size (e.g. 10MB, 100MB, 1GB)")
    parser.add_argument("--output", type=str, default="data/test_corpus.txt", help="Output file path")
    parser.add_argument("--seed", type=int, default=42, help="Random seed for reproducibility")
    args = parser.parse_args()

    target_bytes = parse_size(args.size)
    generate_corpus(args.output, target_bytes, args.seed)

if __name__ == "__main__":
    main()
