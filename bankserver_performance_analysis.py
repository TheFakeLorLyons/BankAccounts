import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import seaborn as sns
from pathlib import Path
import os

class BankServerPerformanceAnalyzer:
    def __init__(self, csv_file_path=None):
        if csv_file_path is None:
            # Default path
            user_profile = os.environ.get('USERPROFILE', '.')
            csv_file_path = Path(user_profile) / 'Documents' / 'BankingApp' / 'performance_log.csv'
        
        self.csv_file = Path(csv_file_path)
        self.data = None
        
    def load_data(self):
        """Load performance data from CSV file"""
        if not self.csv_file.exists():
            print(f"Performance log file not found: {self.csv_file}")
            print("Make sure to:")
            print("1. Create a file named 'enable_performance_log.flag' in your BankingApp directory")
            print("2. Run some requests through your server")
            return False
            
        try:
            self.data = pd.read_csv(self.csv_file)
            self.data['Timestamp'] = pd.to_datetime(self.data['Timestamp'])
            print(f"Loaded {len(self.data)} performance records")
            return True
        except Exception as e:
            print(f"Error loading data: {e}")
            return False
    
    def analyze_by_approach(self):
        """Compare performance between different approaches"""
        if self.data is None:
            print("No data loaded")
            return
            
        approaches = self.data['Approach'].unique()
        print(f"\nApproaches found: {approaches}")
        
        stats = []
        for approach in approaches:
            subset = self.data[self.data['Approach'] == approach]
            if len(subset) > 0:
                stats.append({
                    'Approach': approach,
                    'Count': len(subset),
                    'Avg_Response_ms': subset['ResponseTime_ms'].mean(),
                    'Min_Response_ms': subset['ResponseTime_ms'].min(),
                    'Max_Response_ms': subset['ResponseTime_ms'].max(),
                    'P95_Response_ms': subset['ResponseTime_ms'].quantile(0.95),
                    'Avg_CPU_%': subset['CPU_Usage_%'].mean(),
                    'Max_CPU_%': subset['CPU_Usage_%'].max()
                })
        
        stats_df = pd.DataFrame(stats)
        print("\n=== Performance Comparison ===")
        print(stats_df.round(2))
        
        return stats_df
    
    def plot_response_times(self):
        """Create response time comparison plots"""
        if self.data is None:
            return
            
        plt.figure(figsize=(15, 10))
        
        # Response time distribution
        plt.subplot(2, 2, 1)
        for approach in self.data['Approach'].unique():
            subset = self.data[self.data['Approach'] == approach]
            plt.hist(subset['ResponseTime_ms'], alpha=0.7, label=f'{approach}', bins=30)
        plt.xlabel('Response Time (ms)')
        plt.ylabel('Frequency')
        plt.title('Response Time Distribution')
        plt.legend()
        
        # Box plot comparison
        plt.subplot(2, 2, 2)
        sns.boxplot(data=self.data, x='Approach', y='ResponseTime_ms')
        plt.title('Response Time Box Plot')
        plt.xticks(rotation=45)
        
        # CPU usage comparison
        plt.subplot(2, 2, 3)
        sns.boxplot(data=self.data, x='Approach', y='CPU_Usage_%')
        plt.title('CPU Usage Box Plot')
        plt.xticks(rotation=45)
        
        # Time series
        plt.subplot(2, 2, 4)
        for approach in self.data['Approach'].unique():
            subset = self.data[self.data['Approach'] == approach].sort_values('Timestamp')
            plt.plot(subset['Timestamp'], subset['ResponseTime_ms'], 
                    label=f'{approach}', marker='o', markersize=2, alpha=0.7)
        plt.xlabel('Time')
        plt.ylabel('Response Time (ms)')
        plt.title('Response Time Over Time')
        plt.legend()
        plt.xticks(rotation=45)
        
        plt.tight_layout()
        plt.show()
    
    def create_detailed_report(self):
        """Generate detailed performance report"""
        if self.data is None:
            return
            
        print("\n" + "="*60)
        print("DETAILED PERFORMANCE ANALYSIS REPORT")
        print("="*60)
        
        # Overall statistics
        print(f"\nTotal requests analyzed: {len(self.data)}")
        print(f"Time range: {self.data['Timestamp'].min()} to {self.data['Timestamp'].max()}")
        
        # Performance by approach
        for approach in self.data['Approach'].unique():
            subset = self.data[self.data['Approach'] == approach]
            print(f"\n--- {approach.upper()} APPROACH ---")
            print(f"Requests: {len(subset)}")
            print(f"Response Times:")
            print(f"  Average: {subset['ResponseTime_ms'].mean():.2f}ms")
            print(f"  Median: {subset['ResponseTime_ms'].median():.2f}ms")
            print(f"  Min: {subset['ResponseTime_ms'].min():.2f}ms")
            print(f"  Max: {subset['ResponseTime_ms'].max():.2f}ms")
            print(f"  95th percentile: {subset['ResponseTime_ms'].quantile(0.95):.2f}ms")
            print(f"  99th percentile: {subset['ResponseTime_ms'].quantile(0.99):.2f}ms")
            print(f"  Standard deviation: {subset['ResponseTime_ms'].std():.2f}ms")
            
            print(f"CPU Usage:")
            print(f"  Average: {subset['CPU_Usage_%'].mean():.2f}%")
            print(f"  Peak: {subset['CPU_Usage_%'].max():.2f}%")
            print(f"  Min: {subset['CPU_Usage_%'].min():.2f}%")
        
        # Command type analysis
        if 'Request' in self.data.columns:
            print(f"\n--- COMMAND TYPE ANALYSIS ---")
            self.data['Command'] = self.data['Request'].str.split('|').str[0]
            cmd_stats = self.data.groupby(['Approach', 'Command']).agg({
                'ResponseTime_ms': ['count', 'mean', 'std'],
                'CPU_Usage_%': 'mean'
            }).round(2)
            print(cmd_stats)
        
        # Speed comparison
        if len(self.data['Approach'].unique()) > 1:
            approaches = list(self.data['Approach'].unique())
            if len(approaches) == 2:
                approach1, approach2 = approaches
                data1 = self.data[self.data['Approach'] == approach1]['ResponseTime_ms']
                data2 = self.data[self.data['Approach'] == approach2]['ResponseTime_ms']
                
                if len(data1) > 0 and len(data2) > 0:
                    speedup = data1.mean() / data2.mean()
                    print(f"\n--- PERFORMANCE COMPARISON ---")
                    print(f"{approach2} is {speedup:.2f}x {'faster' if speedup > 1 else 'slower'} than {approach1}")
                    print(f"Average response time improvement: {data1.mean() - data2.mean():.2f}ms")
                    
                    # CPU usage comparison
                    cpu1 = self.data[self.data['Approach'] == approach1]['CPU_Usage_%'].mean()
                    cpu2 = self.data[self.data['Approach'] == approach2]['CPU_Usage_%'].mean()
                    cpu_reduction = ((cpu1 - cpu2) / cpu1) * 100 if cpu1 > 0 else 0
                    print(f"CPU usage reduction: {cpu_reduction:.1f}%")

    def export_summary(self, filename='performance_summary.txt'):
        """Export summary to text file"""
        if self.data is None:
            return
            
        output_path = self.csv_file.parent / filename
        with open(output_path, 'w') as f:
            # Redirect print output to file
            import sys
            original_stdout = sys.stdout
            sys.stdout = f
            
            self.create_detailed_report()
            
            sys.stdout = original_stdout
        
        print(f"Summary exported to: {output_path}")

def main():
    analyzer = BankServerPerformanceAnalyzer()
    
    if not analyzer.load_data():
        print("\nTo enable performance logging:")
        print("1. Create an empty file named 'enable_performance_log.flag'")
        print("   in your Documents/BankingApp directory")
        print("2. Add the PerformanceMonitor code to your BankServer")
        print("3. Run your server and make some requests")
        print("4. Run this script again to see the analysis")
        return
    
    # Analyze performance
    stats_df = analyzer.analyze_by_approach()
    
    # Create detailed report
    analyzer.create_detailed_report()
    
    # Create plots
    try:
        analyzer.plot_response_times()
        analyzer.export_summary()
    except Exception as e:
        print(f"Error creating plots: {e}")
        print("You may need to install matplotlib and seaborn: pip install matplotlib seaborn pandas")

if __name__ == "__main__":
    main()