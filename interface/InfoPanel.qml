import QtQuick
import QtQuick.Controls
import "./dialogs"

Rectangle {
	id: infopanel
	color: interface_background_color
	width: 224 * scale_factor
	clip: true
	
	readonly property var end_turn_button: end_turn_button_internal
	readonly property var province_game_data: selected_province ? selected_province.game_data : null
	readonly property var selected_site_game_data: selected_site ? selected_site.game_data : null
	property bool viewing_population: false
	property bool viewing_population_units: false
	property bool viewing_holding_info: false
	
	onSelected_site_game_dataChanged: {
		if (selected_site_game_data === null) {
			viewing_population_units = false
		}
	}
	
	PanelTiledBackground {
	}
	
	Rectangle {
		color: "gray"
		anchors.top: parent.top
		anchors.bottom: parent.bottom
		anchors.bottomMargin: 15 * scale_factor
		anchors.right: parent.right
		width: 1 * scale_factor
	}
	
	MouseArea {
		id: infopanel_mouse_area
		anchors.fill: parent
		hoverEnabled: true
		
		onContainsMouseChanged: {
			if (containsMouse) {
				status_text = ""
			}
		}
	}
	
	/*
	Row {
		id: button_row
		anchors.top: parent.top
		anchors.topMargin: 6 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		spacing: 4 * scale_factor
		
		IconButton {
			id: transport_button
			icon_identifier: "railroad"
			visible: false
			
			onReleased: {
				menu_stack.push("TransportView.qml", {
					domain: metternich.game.player_domain
				})
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "View Transport"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: industry_button
			icon_identifier: "settlement"
			visible: false
			
			onReleased: {
				menu_stack.push("IndustryView.qml", {
					domain: metternich.game.player_domain,
					interface_style: map_view.interface_style
				})
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "View Industry"
				} else {
					status_text = ""
				}
			}
		}
	}
	*/
	
	NormalText {
		id: title
		anchors.top: parent.top
		anchors.topMargin: 16 * scale_factor
		anchors.left: parent.left
		anchors.leftMargin: 8 * scale_factor
		anchors.right: parent.right
		anchors.rightMargin: 8 * scale_factor
		horizontalAlignment: Text.AlignHCenter
		wrapMode: Text.WordWrap
		text: selected_site ? selected_site.game_data.titled_name
				: (selected_civilian_unit ? selected_civilian_unit.type.name
					: (selected_province ? selected_province.game_data.current_cultural_name
						: (metternich.game.player_character ? metternich.game.player_character.game_data.titled_name : "")
					)
				)
	}
	
	Image {
		id: icon
		anchors.top: title.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		source: icon_identifier.length > 0 ? ("image://icon/" + icon_identifier) : "image://empty/"
		visible: !selected_garrison && !population_info_text.visible && icon_identifier.length > 0
		
		readonly property string icon_identifier: selected_civilian_unit ? selected_civilian_unit.icon.identifier : (
			selected_site ? (
				(selected_site.holding && selected_site.game_data.holding_type !== null) ? "" : (
					selected_site.map_data.resource && selected_site.map_data.resource.icon ? selected_site.map_data.resource.icon.identifier : (selected_site.map_data.resource && selected_site.map_data.resource.commodity ? selected_site.map_data.resource.commodity.icon.identifier : "")
				)
			) : ""
		)
		
		MouseArea {
			anchors.fill: parent
			hoverEnabled: true
			
			onEntered: {
				status_text = title.text
				if (subtitle.text.length > 0) {
					status_text += " (" + subtitle.text + ")"
				}
			}
			
			onExited: {
				status_text = ""
			}
		}
	}
	
	CharacterPortraitButton {
		id: character_portrait
		anchors.top: title.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		character: metternich.game.player_character
		visible: !selected_site && !selected_garrison && !selected_civilian_unit && !selected_province
	}
	
	SmallText {
		id: subtitle
		anchors.top: icon.visible ? icon.bottom : (character_portrait.visible ? character_portrait.bottom : title.bottom)
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		horizontalAlignment: Text.AlignHCenter
		text: selected_province && selected_garrison ? (selected_province.water_zone ? "Fleet" : "Garrison") : format_text((selected_site && !selected_garrison) ? (
			selected_site.holding ? "" : (
				selected_site.map_data.resource ? (selected_site.map_data.resource.natural_wonder ? "Natural Wonder" : selected_site.map_data.resource.name) : ""
			)
		) : (selected_civilian_unit ? selected_civilian_unit.name
			: (!selected_province && metternich.game.player_character && metternich.game.player_character.game_data.character_class ? ("Level " + metternich.game.player_character.game_data.level + " " + metternich.game.player_character.game_data.character_class.name) : "")))
		visible: !population_info_text.visible && text.length > 0
		
		readonly property string site_title_name: selected_site_game_data ? selected_site_game_data.title_name : ""
	}
	
	Row {
		anchors.bottom: building_portrait_grid.top
		anchors.bottomMargin: 8 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		height: Math.max(feature_row.height, scripted_modifier_row.height)
		spacing: 4 * scale_factor
		visible: (selected_province !== null || selected_site !== null) && !selected_garrison && !viewing_population && !viewing_population_units && !viewing_holding_info
		
		CustomIconImage {
			id: terrain_icon
			name: terrain ? terrain.name : ""
			icon_identifier: terrain ? terrain.icon.identifier : "mountains"
			description: terrain ? terrain.get_modifier_string(selected_province) : ""
			visible: selected_province !== null && terrain !== null
			
			readonly property var terrain: selected_province ? selected_province.map_data.terrain : null
		}
		
		FeatureRow {
			id: feature_row
			anchors.verticalCenter: parent.verticalCenter
			location: selected_site !== null ? selected_site : selected_province
			visible: location && location.game_data.features.length > 0
		}
		
		CustomIconImage {
			id: pathway_icon
			name: pathway ? pathway.name : ""
			icon_identifier: pathway ? pathway.icon.identifier : "mountains"
			description: pathway ? pathway.get_modifier_qstring(selected_province, true) : ""
			visible: selected_province !== null && pathway !== null
			
			readonly property var pathway: selected_province ? selected_province.game_data.pathway : null
		}
		
		Repeater {
			model: selected_province !== null ? selected_province.routes : (selected_site !== null ? selected_site.routes : [])
			
			CustomIconImage {
				id: route_icon
				name: route.name
				icon_identifier: "road"
				description: modifier_string
				visible: route.game_data.active
				
				readonly property var route: model.modelData
				readonly property string modifier_string: selected_province !== null ? route.game_data.get_province_modifier_string(selected_province) : (selected_site !== null ? route.game_data.get_site_modifier_string(selected_site) : "")
			}
		}
		
		ScriptedModifierRow {
			id: scripted_modifier_row
			anchors.verticalCenter: parent.verticalCenter
			scope: selected_site !== null ? selected_site : selected_province
			visible: scope !== null && scope.game_data.scripted_modifiers.length > 0
		}
	}
	
	BuildingPortraitGrid {
		id: building_portrait_grid
		anchors.bottom: bottom_button_row.top
		anchors.bottomMargin: 8 * scale_factor
		anchors.left: parent.left
		anchors.right: parent.right
		visible_rows: 2
		visible: selected_site !== null && selected_site.holding && !selected_garrison && !viewing_population && !viewing_population_units && !viewing_holding_info
		building_slots: selected_site !== null && selected_site.holding ? selected_site_game_data.visible_building_slots : []
	}
	
	SitePortraitGrid {
		id: site_portrait_grid
		anchors.bottom: bottom_button_row.top
		anchors.bottomMargin: 8 * scale_factor
		anchors.left: parent.left
		anchors.right: parent.right
		visible_rows: 2
		visible: selected_province !== null && !selected_garrison && !viewing_population
		sites: selected_province ? selected_province.game_data.visible_sites : []
	}
	
	SmallText {
		id: info_text
		anchors.top: title.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		text: format_text(
			selected_province ? (
				(selected_province.game_data.owner !== null ? ("Domain: " + selected_province.game_data.owner.game_data.name) : "")
				+ (selected_province.game_data.owner !== null && selected_province.game_data.owner.game_data.realm !== selected_province.game_data.owner ? ("\nRealm: " + selected_province.game_data.owner.game_data.realm.game_data.name) : "")
				+ ("\nProvince Level: " + selected_province.game_data.level + "/" + selected_province.game_data.max_level)
				+ (selected_province.game_data.owner !== null ? ("\nProvince Loyalty: " + selected_province.game_data.province_loyalty_name) : "")
				+ (population_visible ? ("\nPopulation: " + number_string(selected_province.game_data.population.size)) : "")
				+ (selected_province.game_data.fortification_level > 0 ? ("\nFortification Level: " + selected_province.game_data.fortification_level) : "")
			) : (selected_site_game_data ? (
				(selected_site.game_data.owner !== null && !is_ruin ? ("Domain: " + selected_site.game_data.owner.game_data.name) : "")
				+ (selected_site.game_data.owner !== null && selected_site.game_data.owner.game_data.realm !== selected_site.game_data.owner && !is_ruin ? ("\nRealm: " + selected_site.game_data.owner.game_data.realm.game_data.name) : "")
				+ ((selected_site.holding_type !== null && !is_ruin) ? ("\nHolding Level: " + selected_site_game_data.holding_level + " (" + selected_site.holding_type.domain_skill.name + " " + selected_site_game_data.weighted_holding_level_percent + "%)") : "")
				+ (construction_levels_string.length > 0 ? ("\n" + construction_levels_string) : "")
				+ (holding_type !== null && population_visible ? ("\nPopulation: " + number_string(selected_site_game_data.population.size)) : "")
			) : "")
		)
		visible: (selected_province || selected_site) && !selected_garrison && !viewing_population && !viewing_population_units
		
		readonly property var holding_type: selected_site_game_data ? selected_site_game_data.holding_type : null
		readonly property bool is_ruin: selected_site_game_data ? selected_site_game_data.ruin : null
		readonly property string construction_levels_string: selected_site && selected_site.holding_type !== null && !is_ruin && selected_site_game_data.construction_levels.length > 0 ? get_construction_levels_string(selected_site_game_data.construction_levels) : ""
		
		function get_construction_levels_string(construction_levels) {
			var str = ""
			
			for (var kv_pair of construction_levels) {
				var construction_type = kv_pair.key
				var construction_level = kv_pair.value
				
				if (!construction_type.show_level) {
					continue
				}
				
				if (str.length > 0) {
					str += "\n"
				}
				
				str += construction_type.name + " Level: " + construction_level
			}
			
			return str
		}
		
		function get_commodity_outputs_string(commodity_outputs) {
			var str = ""
			
			for (var kv_pair of commodity_outputs) {
				var commodity = kv_pair.key
				
				if (str.length > 0) {
					str += "\n"
				}
				
				if (commodity === metternich.defines.wealth_commodity) {
					str += "Income"
				} else {
					str += commodity.name + " Output"
				}
				
				str += ": " + selected_site_game_data.get_commodity_output_qstring(commodity)
			}
			
			return str
		}
	}
	
	Column {
		id: stat_column
		anchors.top: info_text.bottom
		anchors.topMargin: 4 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		spacing: 8 * scale_factor
		visible: info_text.visible
		
		Row {
			id: site_attribute_row
			anchors.horizontalCenter: parent.horizontalCenter
			spacing: 8 * scale_factor
			visible: selected_site_game_data !== null && selected_site_game_data.attribute_values.length > 0
			
			Repeater {
				model: selected_site_game_data ? selected_site_game_data.attribute_values : []
				
				StatItem {
					name: attribute ? attribute.name : ""
					icon_identifier: attribute ? attribute.tiny_icon.identifier : ""
					text: number_string(attribute_value)
					
					readonly property var attribute: model.modelData.key
					readonly property int attribute_value: model.modelData.value
				}
			}
		}
		
		Row {
			id: commodity_output_and_efficiency_row
			anchors.horizontalCenter: parent.horizontalCenter
			spacing: 8 * scale_factor
			visible: (selected_site_game_data !== null && selected_site_game_data.commodity_outputs.length > 0) || selected_province !== null || (selected_site_game_data !== null && selected_site_game_data.owner !== null && selected_site_game_data.holding_type !== null && selected_site_game_data.holding_type.economic)
			
			Repeater {
				model: selected_site_game_data ? selected_site_game_data.commodity_outputs : []
				
				StatItem {
					name: commodity ? (commodity.is_wealth() ? "Income" : (commodity.name + " Output")) : ""
					icon_identifier: commodity ? commodity.tiny_icon.identifier : ""
					text: commodity ? selected_site_game_data.get_commodity_output_qstring(commodity) : ""
					
					readonly property var commodity: model.modelData.key
				}
			}
			
			StatItem {
				name: "Taxation Income"
				icon_identifier: "trade_consulate"
				text: selected_province ? selected_province.game_data.province_level_taxation : ""
				visible: selected_province !== null && selected_province.game_data.owner !== null && selected_province.game_data.province_level_taxation.length > 0
			}
			
			StatItem {
				name: "Tolls"
				icon_identifier: "trade_consulate"
				text: selected_province ? selected_province.game_data.tolls : ""
				visible: selected_province !== null && selected_province.game_data.owner !== null && selected_province.game_data.tolls.length > 0
			}
						
			StatItem {
				name: "Administrative Efficiency"
				icon_identifier: "law"
				text: selected_province ? (number_string(selected_province.game_data.administrative_efficiency) + "%") : ""
				visible: selected_province !== null && selected_province.game_data.owner !== null
			}
			
			/*
			StatItem {
				name: "Taxation Efficiency"
				icon_identifier: "trade_consulate"
				text: selected_province ? (number_string(selected_province.game_data.taxation_efficiency) + "%") : ""
				visible: selected_province !== null && selected_province.game_data.owner !== null
			}
			*/
			
			StatItem {
				name: "Trade Efficiency"
				icon_identifier: "trade_consulate"
				text: number_string(trade_efficiency) + "%"
				visible: trade_efficiency > 0
				
				readonly property int trade_efficiency: selected_province !== null && selected_province.game_data.owner !== null ? selected_province.game_data.trade_efficiency : (selected_site_game_data !== null && selected_site_game_data.owner !== null && selected_site_game_data.holding_type !== null && selected_site_game_data.holding_type.economic ? selected_site_game_data.trade_efficiency : 0)
			}
			
			StatItem {
				name: "Trade Power"
				icon_identifier: "trade_consulate"
				text: selected_site_game_data ? (number_string(selected_site_game_data.trade_power) + "%") : ""
				visible: selected_site_game_data !== null && selected_site_game_data.owner !== null && selected_site_game_data.holding_type !== null && selected_site_game_data.holding_type.economic
			}
		}
	}
	
	CivilianUnitInfoArea {
		id: civilian_unit_info_area
		anchors.top: subtitle.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.bottom: bottom_button_row.top
		anchors.bottomMargin: 16 * scale_factor
		anchors.left: parent.left
		anchors.right: parent.right
		visible: selected_civilian_unit !== null
	}
	
	MilitaryUnitGrid {
		id: military_unit_grid
		anchors.top: subtitle.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.bottom: bottom_button_row.top
		anchors.bottomMargin: 16 * scale_factor
		anchors.left: parent.left
		anchors.right: parent.right
		visible: selected_province !== null && selected_garrison
	}
	
	SmallText {
		id: population_info_text
		anchors.top: title.bottom
		anchors.topMargin: 12 * scale_factor
		anchors.left: parent.left
		anchors.leftMargin: 16 * scale_factor
		text: population ? format_text(
			"Population: " + number_string(population.size)
			 + (selected_site !== null ? ("\nPopulation Capacity: " + number_string(selected_site_game_data.population_capacity)) : "")
			 + (selected_site !== null && population.size > 0 ? ("\nPopulation Growth: " + selected_site_game_data.population_growth_rate + "%") : "")
			 + "\nLiteracy: " + population.literacy_rate + "%"
			 + "\nConsciousness: " + population.average_consciousness
			 + "\nMilitancy: " + population.average_militancy
		) : ""
		visible: !selected_garrison && viewing_population && ((selected_site !== null && selected_site.game_data.can_have_population() && selected_site.game_data.is_built()) || selected_province !== null)
		
		readonly property var population: selected_site !== null ? selected_site_game_data.population : (selected_province !== null ? selected_province.game_data.population : null)
	}
	
	Grid {
		id: population_chart_grid
		anchors.top: population_info_text.bottom
		anchors.topMargin: 12 * scale_factor
		anchors.bottom: bottom_button_row.top
		anchors.bottomMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		columns: 2
		columnSpacing: 16 * scale_factor
		rowSpacing: 8 * scale_factor
		verticalItemAlignment: Grid.AlignVCenter
		visible: population_info_text.visible && population && population.size > 0
		
		readonly property var population: selected_site !== null ? selected_site_game_data.population : (selected_province !== null ? selected_province.game_data.population : null)
		
		Item {
			width: population_type_chart.width
			height: population_type_chart.y + population_type_chart.height
		
			SmallText {
				id: population_type_chart_label
				anchors.horizontalCenter: population_type_chart.horizontalCenter
				text: qsTr("Population Type")
				visible: population_type_chart.visible
			}
			
			PopulationTypeChart {
				id: population_type_chart
				anchors.top: population_type_chart_label.bottom
				anchors.topMargin: 4 * scale_factor
				anchors.horizontalCenter: parent.horizontalCenter
				data_source: population_chart_grid.population
			}
		}
		
		Item {
			width: culture_chart.width
			height: culture_chart.y + culture_chart.height
		
			SmallText {
				id: culture_chart_label
				anchors.horizontalCenter: culture_chart.horizontalCenter
				text: qsTr("Culture")
				visible: culture_chart.visible
			}
			
			CultureChart {
				id: culture_chart
				anchors.top: culture_chart_label.bottom
				anchors.topMargin: 4 * scale_factor
				anchors.horizontalCenter: parent.horizontalCenter
				data_source: population_chart_grid.population
			}
		}
		
		Item {
			width: religion_chart.width
			height: religion_chart.y + religion_chart.height
		
			SmallText {
				id: religion_chart_label
				anchors.horizontalCenter: religion_chart.horizontalCenter
				text: qsTr("Religion")
				visible: religion_chart.visible
			}
			
			ReligionChart {
				id: religion_chart
				anchors.top: religion_chart_label.bottom
				anchors.topMargin: 4 * scale_factor
				anchors.horizontalCenter: parent.horizontalCenter
				data_source: population_chart_grid.population
			}
		}
		
		Item {
			width: ideology_chart.width
			height: ideology_chart.y + ideology_chart.height
		
			SmallText {
				id: ideology_chart_label
				anchors.horizontalCenter: ideology_chart.horizontalCenter
				text: qsTr("Ideology")
				visible: ideology_chart.visible
			}
			
			IdeologyChart {
				id: ideology_chart
				anchors.top: ideology_chart_label.bottom
				anchors.topMargin: 4 * scale_factor
				anchors.horizontalCenter: parent.horizontalCenter
				data_source: population_chart_grid.population
			}
		}
	}
	
	PopulationUnitColumn {
		id: population_unit_column_grid
		anchors.top: title.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.bottom: bottom_button_row.top
		anchors.bottomMargin: 8 * scale_factor
		anchors.left: parent.left
		anchors.leftMargin: 8 * scale_factor
		anchors.right: parent.right
		anchors.rightMargin: 8 * scale_factor
		visible: selected_site !== null && selected_site.game_data.can_have_population() && selected_site.game_data.is_built() && !selected_garrison && viewing_population_units
		population_units: selected_site ? selected_site.game_data.population_units : []
	}
	
	PortraitButton {
		id: holder_portrait
		anchors.top: selected_site !== null && !selected_site.holding ? info_text.bottom : title.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		portrait_identifier: holder ? holder.game_data.portrait.identifier : ""
		visible: holder !== null && (viewing_holding_info || (selected_site !== null && !selected_site.holding)) && !viewing_population && !viewing_population_units
		circle: true
		
		readonly property var holder: selected_site !== null && selected_site.holding && province_game_data ? province_game_data.governor : null
		
		onClicked: {
			character_dialog.character = holder
			character_dialog.open()
		}
		
		onHoveredChanged: {
			if (hovered && holder !== null) {
				status_text = holder.game_data.titled_name
			} else {
				status_text = ""
			}
		}
	}
	
	SmallText {
		id: output_info_text
		anchors.top: holder_portrait.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.left: parent.left
		anchors.leftMargin: 16 * scale_factor
		text: selected_site_game_data ? format_text(commodity_outputs_to_string(selected_site_game_data.commodity_outputs)) : ""
		visible: selected_site !== null && selected_site.holding && selected_site.game_data.holding_type !== null && !selected_garrison && viewing_holding_info
		
		function commodity_outputs_to_string(commodity_outputs) {
			var str = ""
			
			for (var i = 0; i < commodity_outputs.length; i++) {
				var commodity = commodity_outputs[i].key
				
				if (commodity.local) {
					continue
				}
				
				if (str.length > 0) {
					str += "\n"
				}
				
				str += commodity.name + (commodity.storable ? " Output" : "") + ": " + selected_site_game_data.get_commodity_output_qstring(commodity)
			}
			
			return str
		}
	}
	
	Row {
		id: bottom_button_row
		anchors.horizontalCenter: parent.horizontalCenter
		anchors.bottom: parent.bottom
		anchors.bottomMargin: 4 * scale_factor
		spacing: 4 * scale_factor
		
		IconButton {
			id: end_turn_button_internal
			icon_identifier: "flag"
			
			onClicked: {
				metternich.game.do_turn()
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = format_text("~<E~>nd Turn")
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: population_button
			icon_identifier: "labor_hammer"
			visible: ((selected_site !== null && selected_site.game_data.can_have_population() && selected_site.game_data.is_built()) || selected_province !== null) && !selected_garrison && !viewing_population
			
			onClicked: {
				viewing_population = true
				viewing_population_units = false
				viewing_holding_info = false
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "View " + (selected_site !== null ? "Holding" : "Province") + " Population"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: population_units_button
			icon_identifier: "craftsmen_light_small"
			visible: selected_site !== null && selected_site.game_data.can_have_population() && selected_site.game_data.is_built() && !selected_garrison && !viewing_population_units
			
			onClicked: {
				viewing_population_units = true
				viewing_population = false
				viewing_holding_info = false
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "View Population Units"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: garrison_button
			icon_identifier: "rifle_infantry_light_small"
			visible: selected_province !== null && !selected_garrison && selected_province.game_data.military_unit_category_counts.length > 0
			
			onReleased: {
				selected_garrison = true
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "View Garrison"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: garrison_details_button
			icon_identifier: "crossed_sabers"
			visible: selected_garrison && selected_province !== null && selected_province.game_data.get_domain_military_units_qvariant_list(metternich.game.player_domain).length > 0
			
			onReleased: {
				garrison_dialog.open()
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "View Garrison Details"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: explore_dungeon_button
			icon_identifier: "skull"
			visible: selected_garrison && selected_province !== null && selected_province.game_data.ruin_sites.length > 0 && selected_province.game_data.get_domain_military_units_qvariant_list(metternich.game.player_domain).length > 0 && can_visit_dungeons(metternich.selected_military_units) && get_visitable_dungeons_in_province(selected_province).length > 0
			
			onClicked: {
				dungeon_dialog.ruin_sites = get_visitable_dungeons_in_province(selected_province)
				dungeon_dialog.open()
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Explore Ruin"
				} else {
					status_text = ""
				}
			}
			
			function can_visit_dungeons(selected_military_units, province) {
				if (selected_military_units.length === 0) {
					return false
				}
				
				return true
			}
			
			function get_visitable_dungeons_in_province(province) {
				var ruin_sites = []
				
				for (var ruin_site of province.game_data.ruin_sites) {
					if (ruin_site.game_data.can_be_visited_by(metternich.game.player_domain)) {
						ruin_sites.push(ruin_site)
					}
				}
				
				return ruin_sites
			}
		}
		
		IconButton {
			id: recruit_military_units_button
			icon_identifier: "musket"
			visible: !selected_garrison && selected_province !== null && selected_province.game_data.owner == metternich.game.player_domain && !viewing_population
			
			onReleased: {
				military_unit_recruiment_dialog.open()
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Recruit Military Units"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: output_button
			icon_identifier: "cog"
			//visible: selected_site !== null && selected_site.holding && selected_site.game_data.holding_type !== null && !selected_garrison && !viewing_holding_info
			visible: false
			
			onClicked: {
				viewing_holding_info = true
				viewing_population = false
				viewing_population_units = false
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "View Holding Info"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: back_to_holding_button
			icon_identifier: "settlement"
			visible: selected_site !== null && !selected_garrison && (viewing_population || viewing_population_units)
			
			onClicked: {
				viewing_population = false
				viewing_population_units = false
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = selected_site.holding ? "Back to Holding" : "Back to Site"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: back_to_province_button
			icon_identifier: "mountains"
			visible: (selected_province !== null && (selected_garrison || viewing_population)) || selected_site !== null
			
			onClicked: {
				selected_garrison = false
				viewing_population = false
				if (selected_site !== null) {
					selected_civilian_unit = null
					selected_province = selected_site.game_data.province
					selected_site = null
				}
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = selected_site !== null ? "To Province" : "Back to Province"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: output_back_button
			icon_identifier: "settlement"
			visible: selected_site !== null && selected_site.holding && selected_site.game_data.holding_type !== null && !selected_garrison && viewing_holding_info
			
			onClicked: {
				viewing_holding_info = false
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Back to Holding"
				} else {
					status_text = ""
				}
			}
		}
		
		Repeater {
			model: metternich.get_province_task_type_count()
			
			IconButton {
				id: do_province_task_button
				icon_identifier: can_potentially_do_task ? (selected_province.game_data.get_task_icon(task_type).identifier + (can_do_task ? "" : "/grayscale")) : "skull"
				visible: selected_province !== null && (is_task_underway || can_potentially_do_task)
				enabled: selected_province !== null && (is_task_underway || can_do_task)
				tooltip: enabled ? "" : small_text(undoable_reason)
				
				readonly property int task_type: model.modelData
				
				//the turn is referenced here so that this property updates whenever a turn passes
				//the player domain civilian units are referenced here so that this property updates whenever a civilian unit is deployed or disbanded
				readonly property bool can_potentially_do_task: selected_province !== null && !is_task_underway && metternich.game.turn >= 0 && metternich.game.player_domain.game_data.civilian_units.length >= 0 ? selected_province.game_data.can_potentially_do_task(task_type, metternich.game.player_domain) : false
				
				readonly property string undoable_reason: selected_province !== null && can_potentially_do_task && !is_task_underway && metternich.game.turn >= 0 && metternich.game.player_domain.game_data.civilian_units.length >= 0 && metternich.game.player_domain.game_data.economy.stored_commodities.length >= 0 ? selected_province.game_data.can_do_task(task_type, metternich.game.player_domain) : ""
				readonly property bool can_do_task: undoable_reason.length === 0
				
				readonly property bool is_task_underway: selected_province !== null && metternich.game.turn >= 0 && metternich.game.player_domain.game_data.civilian_units.length >= 0 && selected_province.game_data.task_count >= 0 ? selected_province.game_data.is_task_underway(task_type, metternich.game.player_domain) : false
				
				onClicked: {
					if (selected_province.game_data.is_task_underway(task_type, metternich.game.player_domain)) {
						cancel_province_task_dialog.province = selected_province
						cancel_province_task_dialog.task_type = task_type
						cancel_province_task_dialog.open()
						cancel_province_task_dialog.receive_focus()
					} else {
						if (selected_province.game_data.can_do_task(task_type, metternich.game.player_domain).length === 0) {
							selected_province.game_data.do_task(task_type, metternich.game.player_domain)
						} else {
							metternich.defines.error_sound.play()
						}
					}
					
					update_status_text()
				}
				
				onHoveredChanged: {
					if (hovered) {
						update_status_text()
					} else {
						status_text = ""
					}
				}
				
				function update_status_text() {
					if (selected_province.game_data.is_task_underway(task_type, metternich.game.player_domain)) {
						status_text = format_text(selected_province.game_data.get_task_cancellation_string(task_type))
					} else {
						status_text = format_text(selected_province.game_data.get_task_string(task_type))
					}
				}
			}
		}
		
		IconButton {
			id: cancel_work_button
			icon_identifier: "cog"
			visible: selected_civilian_unit !== null && selected_civilian_unit.working
			
			onClicked: {
				selected_civilian_unit.cancel_work()
				selected_civilian_unit = null
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Cancel Work"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: cancel_move_button
			icon_identifier: "compass"
			visible: selected_civilian_unit !== null && selected_civilian_unit.moving
			
			onClicked: {
				selected_civilian_unit.cancel_move()
				selected_civilian_unit = null
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Cancel Move"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: disband_button
			icon_identifier: "skull"
			visible: selected_civilian_unit !== null
			
			onClicked: {
				selected_civilian_unit.disband()
				selected_civilian_unit = null
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Disband Civilian Unit"
				} else {
					status_text = ""
				}
			}
		}
	}
}
