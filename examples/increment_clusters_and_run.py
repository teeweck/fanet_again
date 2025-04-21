import json
import subprocess

def increment_clusters_and_run(filename):
    try:
        # Load the existing JSON
        with open(filename, 'r') as f:
            config = json.load(f)

        # Parse the existing values
        current_clusters = config.get('nClusters', 0)
        cluster_nodes_str = config.get('nClusterNodes', "")
        cluster_nodes_list = [int(x) for x in cluster_nodes_str.strip().split()]

        # Add one new cluster with a default of 3 nodes
        new_cluster_size = 5
        cluster_nodes_list.append(new_cluster_size)
        new_clusters = current_clusters + 1
        new_nNodes = sum(cluster_nodes_list)

        # Update the config
        config['nClusters'] = new_clusters
        config['nClusterNodes'] = ' '.join(map(str, cluster_nodes_list))
        config['nNodes'] = new_nNodes + 1

        # Save it back
        with open(filename, 'w') as f:
            json.dump(config, f, indent=2)

        print(f"[✓] Incremented to {new_clusters} clusters. Total nodes: {new_nNodes}")
        print(f"[→] Cluster nodes: {config['nClusterNodes']}")

        # Run the simulation
        print("[⚙️] Running simulation...")
        result = subprocess.run(["./ns3", "run", "scratch/fanetSimulation.cc"], capture_output=True, text=True)

        if result.returncode == 0:
            print("[✓] Simulation complete.")
            print(result.stdout)
        else:
            print("[✗] Simulation failed.")
            print(result.stderr)

    except Exception as e:
        print(f"[✗] Error: {e}")

# Usage
if __name__ == "__main__":

    config_path = "/home/ninja/Documents/Internship/tar_files/ns-allinone-3.37/ns-3.37/scratch/config.json"

    # Load current cluster count
    with open(config_path, 'r') as f:
        config = json.load(f)

    start_clusters = config.get('nClusters', 0)
    target_clusters = 40

    for i in range(start_clusters, target_clusters):
        increment_clusters_and_run(config_path)
