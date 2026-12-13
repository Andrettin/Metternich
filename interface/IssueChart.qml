import QtQuick
import QtQuick.Controls
import QtCharts

PopulationChart {
	id: chart
	
	Connections {
		target: chart.data_source
		ignoreUnknownSignals: true //as there may be no selected data source
		
		function onIssue_sizes_changed() {
			chart.update_chart()
		}
	}

	function update_chart() {
		pie_series.clear()

		if (chart.population_data === null && chart.data_source === null) {
			return
		}
		
		var population_per_issue = chart.population_data ? chart.population_data : chart.data_source.issue_sizes
		for (var i = 0; i < population_per_issue.length; i++) {
			var issue = population_per_issue[i].key
			var count = population_per_issue[i].value
			var pie_slice = pie_series.append(issue.name, count)
			pie_slice.color = issue.color
			pie_slice.borderColor = "black"
		}
	}
}
