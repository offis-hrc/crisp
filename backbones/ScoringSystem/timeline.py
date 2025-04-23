import sys
import json
import matplotlib.pyplot as plt


def main(file_path):
    # Load JSON data
    with open(file_path, 'r') as f:
        data = json.load(f)

    history = data["history"]

    # Extract times, values, and labels
    times = [event["time"] for event in history]
    values = [event["value"] for event in history]
    labels = [event["event"] for event in history]

    # Calculate cumulative score
    cumulative_score = []
    total = 0
    for v in values:
        total += v
        cumulative_score.append(total)

    # Determine colors
    colors = [
        'green' if v > 0 else 'red' if v < 0 else 'white'
        for v in values
    ]

    # Plot
    plt.figure(figsize=(12, 6))

    # Line plot for total score
    plt.plot(times, cumulative_score, color='black', linestyle='-', label='Total Score')

    # Scatter plot for individual points
    plt.scatter(times, cumulative_score, c=colors, s=100, edgecolors='black', zorder=5)

    # Labels
    for t, s, label in zip(times, cumulative_score, labels):
        plt.text(t, s + 0.5, label, fontsize=8, rotation=30, ha='left')

    plt.title("Cumulative Score Over Time")
    plt.xlabel("Time (s)")
    plt.ylabel("Total Score")
    plt.grid(True)
    plt.legend()
    plt.tight_layout()
    plt.show()

if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("Usage: python plot_score_history.py <file.json>")
        sys.exit(1)

    main(sys.argv[1])