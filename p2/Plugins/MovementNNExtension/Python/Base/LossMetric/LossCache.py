import os

from matplotlib.backends.backend_agg import FigureCanvasAgg
from matplotlib.figure import Figure

class LossCache:
    def __init__(self):
        self.CacheTrainSet = []
        self.CacheTestSet = []

    def addLossItem(self, lossValue, isTrain):
        ##print("Add Loss Value")
        if isTrain:
            self.CacheTrainSet.append(lossValue)
        else:
            self.CacheTestSet.append(lossValue)

    def save_plot(self, filename="loss_curve.png"):
        """Erzeugt und speichert den Graphen im selben Ordner wie diese Python-Datei."""
        if not self.CacheTrainSet and not self.CacheTestSet:
            print("Keine Loss-Daten zum Plotten vorhanden.")
            return

        # 1. Den exakten Ordner des Skripts ermitteln
        script_dir = os.path.dirname(os.path.abspath(__file__))
        
        # 2. Den Dateinamen mit dem Ordner verknüpfen
        full_path = os.path.join(script_dir, filename)

        figure = Figure(figsize=(10, 5))
        FigureCanvasAgg(figure)
        axes = figure.subplots()

        # Train & Test Kurven einzeichnen
        if self.CacheTrainSet:
            axes.plot(self.CacheTrainSet, label="Train Loss", color="blue", linewidth=1, alpha=0.5)
        if self.CacheTestSet:
            axes.plot(self.CacheTestSet, label="Test Loss", color="red", linewidth=1, alpha=0.5)

        axes.set_title("Training & Test Loss")
        axes.set_xlabel("Steps / Epoch")
        axes.set_ylabel("Loss")
        axes.legend()
        axes.grid(True)

        # 3. Unter dem vollständigen Pfad speichern
        figure.savefig(full_path)
        print(f"Loss-Graph erfolgreich gespeichert unter: {full_path}")
        
        # 4. Auch smoothed version erstellen
        self.save_plot_smoothed("loss_curve_smoothed.png", num_points=50)

    def save_plot_smoothed(self, filename="loss_curve_smoothed.png", num_points=50):
        """Erzeugt smoothed Graphen mit gleitenden Durchschnitten (max 50 Punkte)."""
        if not self.CacheTrainSet and not self.CacheTestSet:
            print("Keine Loss-Daten zum Plotten vorhanden.")
            return

        script_dir = os.path.dirname(os.path.abspath(__file__))
        full_path = os.path.join(script_dir, filename)

        # Gleitenden Durchschnitt berechnen
        def moving_average(data, window_size):
            if len(data) <= window_size:
                return data
            smoothed = []
            for i in range(len(data) - window_size + 1):
                smoothed.append(sum(data[i:i+window_size]) / window_size)
            return smoothed

        # Binning für max num_points
        def bin_data(data, num_bins):
            if len(data) <= num_bins:
                return data
            bin_size = len(data) // num_bins
            binned = []
            for i in range(0, len(data), bin_size):
                binned.append(sum(data[i:i+bin_size]) / len(data[i:i+bin_size]))
            return binned[:num_bins]

        figure = Figure(figsize=(10, 5))
        FigureCanvasAgg(figure)
        axes = figure.subplots()

        # Train & Test smoothed
        if self.CacheTrainSet:
            smoothed_train = bin_data(self.CacheTrainSet, num_points)
            axes.plot(smoothed_train, label="Train Loss (Smoothed)", color="blue", linewidth=2)
        if self.CacheTestSet:
            smoothed_test = bin_data(self.CacheTestSet, num_points)
            axes.plot(smoothed_test, label="Test Loss (Smoothed)", color="red", linewidth=2)

        axes.set_title(f"Training & Test Loss (Smoothed to {num_points} Points)")
        axes.set_xlabel("Binned Steps / Epoch")
        axes.set_ylabel("Loss")
        axes.legend()
        axes.grid(True)

        figure.savefig(full_path)
        print(f"Smoothed Loss-Graph erfolgreich gespeichert unter: {full_path}")

    def __del__(self):
        # Optional: Versucht beim Löschen des Objekts automatisch zu speichern
        try:
            self.save_plot("loss_curve_final.png")
        except Exception:
            pass


######  DEBUG  ######
def TEST():
    cache = LossCache()

    for i in range(0,100):
        cache.addLossItem(1 / (i + 1) + i * 3, True)
    for i in range(0,100):
        cache.addLossItem(1 /  (i+1) + 2, False)
    cache.save_plot()

#TEST()