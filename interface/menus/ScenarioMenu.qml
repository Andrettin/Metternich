import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import scenario_model
import ".."
import "../dialogs"

MenuBase {
	id: scenario_menu
	
	property var loading_scenario: false
	property var map_template_loaded: false
	property var previous_selected_scenario: null
	property var selected_scenario: null
	readonly property var selected_domain: diplomatic_map.selected_domain
	readonly property var selected_domain_game_data: selected_domain ? selected_domain.game_data : null
	readonly property var selected_domain_population: selected_domain_game_data ? (selected_domain_game_data.provinces.length > 0 ? (diplomatic_map.mode === DiplomaticMap.Mode.Realm ? selected_domain_game_data.realm_population : selected_domain_game_data.country_population) : selected_domain_game_data.population) : null
	property int setup_count: 0
	readonly property var scenarios: metternich.get_top_level_scenarios()
	property string status_text: ""
	readonly property var diplomatic_map_mode: diplomatic_map.mode
	
	MouseArea {
		id: menu_mouse_area
		anchors.fill: parent
		hoverEnabled: true
		
		onContainsMouseChanged: {
			if (typeof status_text !== 'undefined') {
				if (containsMouse) {
					status_text = ""
				}
			}
		}
	}
	
	Item {
		id: top_area
		anchors.left: diplomatic_map_background.left
		anchors.right: parent.right
		anchors.top: parent.top
		height: 16 * scale_factor
		
		SmallText {
			id: status_label
			text: status_text
			anchors.top: parent.top
			anchors.topMargin: 1 * scale_factor
			anchors.left: parent.left
			anchors.leftMargin: 8 * scale_factor
		}
	}
	
	Rectangle {
		id: diplomatic_map_background
		anchors.horizontalCenter: diplomatic_map.horizontalCenter
		anchors.verticalCenter: diplomatic_map.verticalCenter
		width: diplomatic_map.width + 2 * scale_factor
		height: diplomatic_map.height + 2 * scale_factor
		color: Qt.rgba(0.0 / 255.0, 0.0 / 255.0, 0.0 / 255.0, 1)
		border.color: "white"
		border.width: 1 * scale_factor
	}
	
	DiplomaticMap {
		id: diplomatic_map
		anchors.left: scenario_list.right
		anchors.leftMargin: 16 * scale_factor
		anchors.right: map_mode_button_column.left
		anchors.rightMargin: 16 * scale_factor
		anchors.top: top_area.bottom
		anchors.bottom: domain_name_area.top
		anchors.bottomMargin: 16 * scale_factor
		width: 512 * scale_factor
		visible: map_template_loaded
		enabled: !loading_scenario
	}
	
	LargeText {
		id: loading_scenario_label
		anchors.horizontalCenter: diplomatic_map_background.horizontalCenter
		anchors.verticalCenter: diplomatic_map_background.verticalCenter
		text: "Loading..."
		visible: loading_scenario && !map_template_loaded
	}
	
	Column {
		id: map_mode_button_column
		anchors.top: diplomatic_map_background.top
		anchors.right: parent.right
		anchors.rightMargin: 16 * scale_factor
		spacing: 4 * scale_factor
		
		IconButton {
			id: realm_map_mode_button
			icon_identifier: "globe"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.Realm
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.Realm
				if (diplomatic_map.selected_domain !== null && !diplomatic_map.selected_domain.game_data.diplomacy.is_independent()) {
					diplomatic_map.selected_domain = null
				}
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Realm Map"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: political_map_mode_button
			icon_identifier: "flag"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.Political
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.Political
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Political Map"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: landless_domains_button
			icon_identifier: "settlement"
			enabled: !loading_scenario
			highlighted: diplomatic_map.show_landless_domains
			
			onClicked: {
				diplomatic_map.show_landless_domains = !diplomatic_map.show_landless_domains
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Show Landless Domains"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: diplomatic_map_mode_button
			icon_identifier: "treaty"
			tooltip: "Treaty Map"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.Treaty
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.Treaty
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Treaty Map"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: terrain_map_mode_button
			icon_identifier: "mountains"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.Terrain
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.Terrain
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Terrain Map"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: cultural_map_mode_button
			icon_identifier: "music"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.Cultural
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.Cultural
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Cultural Map"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: religious_map_mode_button
			icon_identifier: "wooden_cross"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.Religious
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.Religious
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Religious Map"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: technology_group_map_mode_button
			icon_identifier: "cog"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.TechnologyGroup
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.TechnologyGroup
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Technology Group Map"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: trade_zone_map_mode_button
			icon_identifier: "chest"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.TradeZone
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.TradeZone
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Trade Zone Map"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: temple_map_mode_button
			icon_identifier: "bronze_cross_detailed"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.Temple
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.Temple
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Temple Map"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: cultural_society_map_mode_button
			icon_identifier: "painting"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.CulturalSociety
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.CulturalSociety
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Cultural Society Map"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: government_type_map_mode_button
			icon_identifier: "crown_royal"
			enabled: !loading_scenario
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.GovernmentType
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.GovernmentType
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Government Type Map"
				} else {
					status_text = ""
				}
			}
		}
	}
	
	SmallText {
		id: scenario_text
		text: selected_scenario ? (
			(selected_scenario.timeline ? ("Timeline: " + selected_scenario.timeline.name + "\n\n") : "")
			+ selected_scenario.description
		) : ""
		anchors.left: scenario_list.left
		anchors.leftMargin: 4 * scale_factor
		anchors.right: scenario_list.right
		anchors.rightMargin: 4 * scale_factor
		anchors.top: domain_text_area.top
		wrapMode: Text.WordWrap
	}
	
	Item {
		id: domain_name_area
		anchors.left: domain_text_area.left
		anchors.right: domain_text_area.right
		anchors.bottom: domain_text_area.top
		anchors.bottomMargin: 6 * scale_factor
		height: 26 * scale_factor
		visible: selected_domain !== null
		
		FlagButton {
			id: domain_flag
			anchors.top: parent.top
			anchors.left: parent.left
			flag: selected_domain ? selected_domain.game_data.flag_filepath : ""
			enabled: false
			visible: flag.length > 0
		}
		
		SmallText {
			id: domain_name
			anchors.verticalCenter: parent.verticalCenter
			anchors.left: domain_flag.visible ? domain_flag.right : parent.left
			anchors.leftMargin: domain_flag.visible ? 6 * scale_factor : 0
			text: selected_domain ? selected_domain.game_data.name : ""
		}
	}
	
	Flickable {
		id: domain_text_area
		anchors.left: diplomatic_map.left
		anchors.leftMargin: 4 * scale_factor
		anchors.right: ruler_portrait.left
		anchors.rightMargin: 4 * scale_factor
		anchors.bottom: parent.bottom
		anchors.bottomMargin: 4 * scale_factor
		height: 136 * scale_factor
		contentWidth: contentItem.childrenRect.width
		contentHeight: contentItem.childrenRect.height
		boundsBehavior: Flickable.StopAtBounds
		clip: true
		
		Column {
			spacing: 4 * scale_factor
			width: domain_text_area.width
			
			SmallText {
				id: domain_text
				width: parent.width
				wrapMode: Text.WordWrap
				text: selected_domain && selected_domain_game_data && selected_domain_population ? format_text(
					selected_domain.game_data.type_name
					+ (selected_domain.game_data.diplomacy.overlord ? (
						"\n" + selected_domain.game_data.diplomacy.subject_type.name + " of " + (selected_domain.game_data.diplomacy.overlord.definite_article ? "the " : "") + selected_domain.game_data.diplomacy.overlord.name
					) : "")
					+ "\n" + selected_domain.game_data.title_name
					+ (selected_domain.game_data.diplomacy.vassals.length > 0 ? ("\n" + number_string(selected_domain.game_data.diplomacy.vassals.length) + " " + (selected_domain.game_data.diplomacy.vassals.length > 1 ? "Vassals" : "Vassal")) : "")
					+ (selected_domain.game_data.provinces.length > 0 ? ("\n" + number_string(selected_domain.game_data.provinces.length) + " " + (selected_domain.game_data.provinces.length > 1 ? "Provinces" : "Province")) : "")
					+ "\n" + number_string(selected_domain.game_data.holding_count) + " " + (selected_domain.game_data.holding_count !== 1 ? "Holdings" : "Holding")
					+ ("\nScore: " + number_string(selected_domain.game_data.score) + " (#" + (selected_domain.game_data.score_rank + 1) + ")")
					+ ("\nDomain Power: " + number_string(selected_domain.game_data.domain_power))
					+ (population_visible ? ("\nPopulation: " + number_string(selected_domain_population.size)) : "")
					+ "\nLiteracy: " + selected_domain_population.literacy_rate + "%"
					+ get_resource_counts_string(selected_domain.game_data.economy.resource_counts)
				) : ""
				
				function get_resource_counts_string(resource_counts) {
					var str = "";
					
					var natural_wonder_count = 0
					
					for (const kv_pair of resource_counts) {
						var resource = kv_pair.key
						var count = kv_pair.value
						
						if (resource.natural_wonder) {
							natural_wonder_count += count
							continue
						}
						
						str += "\n" + count + " " + (count > 1 && resource.plural_name.length > 0 ? resource.plural_name : resource.name)
					}
					
					if (natural_wonder_count > 0) {
						str = "\n" + natural_wonder_count + " " + (natural_wonder_count > 1 ? "Natural Wonders" : "Natural Wonder") + str
					}
					
					return str
				}
			}
			
			DomainAttributeGrid {
				id: domain_attribute_grid
				domain: selected_domain
			}
		}
	}
	
	SmallText {
		id: ruler_label
		anchors.verticalCenter: domain_name_area.verticalCenter
		anchors.horizontalCenter: ruler_portrait.horizontalCenter
		width: ruler_portrait.width + 28 * scale_factor
		text: ""
		wrapMode: Text.WordWrap
		horizontalAlignment: Text.AlignHCenter
		visible: ruler_portrait.visible
	}
	
	PortraitButton {
		id: ruler_portrait
		anchors.top: domain_text_area.top
		anchors.right: population_type_chart.left
		anchors.rightMargin: 32 * scale_factor
		portrait_identifier: portrait ? portrait.identifier : ""
		visible: ruler !== null
		
		property var ruler: null
		property var portrait: null
		
		onClicked: {
			character_dialog.character = ruler
			character_dialog.open()
		}
		
		onHoveredChanged: {
			if (hovered) {
				status_text = ruler && selected_domain ? ruler.game_data.titled_name : ""
			} else {
				status_text = ""
			}
		}
	}
	
	TextButton {
		id: view_domain_history_button
		anchors.horizontalCenter: ruler_portrait.horizontalCenter
		anchors.top: ruler_portrait.bottom
		anchors.topMargin: 6 * scale_factor
		text: qsTr("View History")
		visible: ruler_portrait.visible && selected_domain && selected_domain.game_data.historical_rulers.length > 1
		
		onClicked: {
			domestic_view_mode = DomesticView.Mode.DomainHistory
			menu_stack.push("../DomesticView.qml", {
				domain: selected_domain,
				show_buttons: false
			})
		}
	}
	
	SmallText {
		id: population_type_chart_label
		anchors.verticalCenter: ruler_label.verticalCenter
		anchors.horizontalCenter: population_type_chart.horizontalCenter
		text: "Population Type"
		visible: population_type_chart.visible
	}
	
	PopulationTypeChart {
		id: population_type_chart
		anchors.top: culture_chart.top
		anchors.right: culture_chart.left
		anchors.rightMargin: 16 * scale_factor
		visible: population_visible && population_data !== null
	}
	
	SmallText {
		id: culture_chart_label
		anchors.verticalCenter: ruler_label.verticalCenter
		anchors.horizontalCenter: culture_chart.horizontalCenter
		text: "Culture"
		visible: culture_chart.visible
	}
	
	CultureChart {
		id: culture_chart
		anchors.top: culture_chart_label.bottom
		anchors.topMargin: 4 * scale_factor
		anchors.right: religion_chart.left
		anchors.rightMargin: 16 * scale_factor
		visible: population_visible && population_data !== null
	}
	
	SmallText {
		id: religion_chart_label
		anchors.verticalCenter: ruler_label.verticalCenter
		anchors.horizontalCenter: religion_chart.horizontalCenter
		text: "Religion"
		visible: religion_chart.visible
	}
	
	ReligionChart {
		id: religion_chart
		anchors.top: culture_chart.top
		anchors.right: phenotype_chart.left
		anchors.rightMargin: 16 * scale_factor
		visible: population_visible && population_data !== null
	}
	
	SmallText {
		id: phenotype_chart_label
		anchors.verticalCenter: ruler_label.verticalCenter
		anchors.horizontalCenter: phenotype_chart.horizontalCenter
		text: "Phenotype"
		visible: phenotype_chart.visible
	}
	
	PhenotypeChart {
		id: phenotype_chart
		anchors.top: culture_chart.top
		anchors.right: diplomatic_map_background.right
		anchors.rightMargin: 4 * scale_factor
		visible: population_visible && population_data !== null
	}
	
	Rectangle {
		id: scenario_list_border
		anchors.top: scenario_list.top
		anchors.topMargin: -1
		anchors.horizontalCenter: scenario_list.horizontalCenter
		width: scenario_list.width + 2
		height: Math.min(scenario_list.height, scenario_list.contentHeight) + 2
		color: "transparent"
		border.color: "white"
		border.width: 1
	}
	
	TreeView {
		id: scenario_list
		anchors.left: parent.left
		anchors.leftMargin: 16 * scale_factor
		anchors.top: top_area.bottom
		anchors.bottom: button_column.top
		anchors.bottomMargin: 16 * scale_factor
		width: 256 * scale_factor
		height: 128 * scale_factor
		boundsBehavior: Flickable.StopAtBounds
		clip: true
		model: ScenarioModel {}
		delegate: TreeViewDelegate {
			implicitWidth: scenario_list.width
			font.family: berenika_font.name
			font.pixelSize: 10 * scale_factor
			current: selected_scenario == model.scenario
			selected: selected_scenario == model.scenario
			Material.theme: Material.Dark
			Material.accent: "olive"
			
			onClicked: {
				if (selected_scenario === model.scenario || loading_scenario) {
					return
				}
				
				loading_scenario = true
				previous_selected_scenario = selected_scenario
				selected_scenario = model.scenario
				if (previous_selected_scenario === null || previous_selected_scenario.map_template !== selected_scenario.map_template) {
					map_template_loaded = false
				}
				metternich.game.setup_scenario(selected_scenario).then(() => {
					if (previous_selected_scenario === null || previous_selected_scenario.map_template !== selected_scenario.map_template) {
						select_random_domain()
					}
					update_selected_domain_data(diplomatic_map.selected_domain)
					
					metternich.preferences.last_selected_scenario = selected_scenario
					metternich.preferences.save()
					
					loading_scenario = false
					map_template_loaded = true
				})
			}
		}

		onModelChanged: {
			adjust_scenario_list_position(scenarios.indexOf(selected_scenario))
		}
	}
	
	Column {
		id: button_column
		anchors.horizontalCenter: scenario_list.horizontalCenter
		anchors.bottom: diplomatic_map.bottom
		anchors.bottomMargin: 8 * scale_factor
		spacing: 8 * scale_factor
		
		TextButton {
			id: start_game_button
			text: qsTr("Start Game")
			width: 96 * scale_factor
			height: 24 * scale_factor
			enabled: !loading_scenario && selected_domain !== null && selected_domain.game_data.playable
			tooltip: enabled ? "" : small_text(
				selected_domain === null ? "You must select a domain to play" : selected_domain.game_data.get_unplayable_reason()
			)
			
			onClicked: {
				metternich.game.player_domain = selected_domain
				metternich.game.start()
			}
		}
		
		TextButton {
			id: game_rules_button
			text: qsTr("Game Rules")
			width: 96 * scale_factor
			height: 24 * scale_factor
			visible: false
			
			onClicked: {
				menu_stack.push("GameRulesMenu.qml", {
					selected_scenario: scenario_menu.selected_scenario
				})
			}
		}
		
		TextButton {
			id: previous_menu_button
			text: qsTr("Previous Menu")
			width: 96 * scale_factor
			height: 24 * scale_factor
			
			onClicked: {
				menu_stack.pop()
				metternich.game.clear(true)
			}
		}
	}
	
	CharacterDialog {
		id: character_dialog
	}
	
	InventoryDialog {
		id: inventory_dialog
	}
	
	SpellDialog {
		id: spell_dialog
		mode: SpellDialog.Mode.All
	}
	
	ItemShopDialog {
		id: item_shop_dialog
	}
	
	SellItemsDialog {
		id: sell_items_dialog
	}
	
	RecipeDialog {
		id: recipe_dialog
	}
	
	Connections {
		target: metternich.game
		function onSetup_finished() {
			if (selected_scenario.map_template.randomly_generated) {
				diplomatic_map.ocean_suffix = scenario_menu.setup_count
			} else if (selected_scenario.map_template.identifier !== diplomatic_map.ocean_suffix) {
				diplomatic_map.ocean_suffix = selected_scenario.map_template.identifier
			}
			
			if (selected_domain !== null && !metternich.game.domains.includes(selected_domain)) {
				diplomatic_map.selected_domain = null
			}
			
			diplomatic_map.domain_suffix = scenario_menu.setup_count
			
			scenario_menu.setup_count += 1
		}
	}
	
	Component.onCompleted: {
		select_initial_scenario()
	}
	
	function select_initial_scenario() {
		loading_scenario = true
		previous_selected_scenario = selected_scenario
		
		//re-select the last selected scenario, or if there is none, use the default scenario
		if (metternich.preferences.last_selected_scenario !== null) {
			selected_scenario = metternich.preferences.last_selected_scenario
		} else {
			selected_scenario = metternich.defines.default_scenario
		}
		
		var scenario_index = scenarios.indexOf(selected_scenario)
		if (scenario_index !== -1) {
			adjust_scenario_list_position(scenario_index)
		}
		
		metternich.game.setup_scenario(selected_scenario).then(() => {
			select_random_domain()
			
			if (selected_scenario !== metternich.preferences.last_selected_scenario) {
				metternich.preferences.last_selected_scenario = selected_scenario
				metternich.preferences.save()
			}
			
			loading_scenario = false
			map_template_loaded = true
		})
	}
	
	function select_random_domain() {
		if (selected_scenario.default_domains.length > 0) {
			diplomatic_map.selected_domain = selected_scenario.default_domains[random(selected_scenario.default_domains.length)]
		} else {
			diplomatic_map.selected_domain = metternich.game.domains[random(metternich.game.domains.length)]
		}
		if (diplomatic_map.selected_domain.game_data.diplomacy.overlord !== null) {
			diplomatic_map.mode = DiplomaticMap.Mode.Political
		}
		diplomatic_map.center_on_selected_domain_capital()
	}
	
	function adjust_scenario_list_position(scenario_index) {
		if (scenario_index === -1) {
			return
		}
		
		var scenario_rect_top = scenario_index * 20 * scale_factor
		var scenario_rect_bottom = scenario_rect_top + 1 * 20 * scale_factor - 1
		if (scenario_rect_top >= (scenario_list.contentY + scenario_list.height)) {
			scenario_list.contentY = scenario_rect_bottom - scenario_list.height
		} else if (scenario_rect_top < scenario_list.contentY) {
			scenario_list.contentY = scenario_rect_top
		}
	}
	
	function update_selected_domain_data(domain) {
		ruler_portrait.ruler = domain ? domain.game_data.government.ruler : null
		if (ruler_portrait.ruler !== null) {
			ruler_portrait.portrait = ruler_portrait.ruler.game_data.portrait
			ruler_label.text = ruler_portrait.ruler.game_data.get_full_name_for_domain_qstring(domain)
		}
		
		update_selected_domain_population_data(domain)
	}
	
	function update_selected_domain_population_data(domain) {
		var domain_population = domain ? (domain.game_data.provinces.length > 0 ? (diplomatic_map.mode === DiplomaticMap.Mode.Realm ? domain.game_data.realm_population : domain.game_data.country_population) : domain.game_data.population) : null
		
		population_type_chart.population_data = domain_population ? domain_population.type_sizes : null
		culture_chart.population_data = domain_population ? domain_population.culture_sizes : null
		religion_chart.population_data = domain_population ? domain_population.religion_sizes : null
		phenotype_chart.population_data = domain_population ? domain_population.phenotype_sizes : null
	}
	
	onSelected_domainChanged: {
		update_selected_domain_data(selected_domain)
	}
	
	onDiplomatic_map_modeChanged: {
		if (selected_domain !== null) {
			update_selected_domain_population_data(selected_domain)
		}
	}
}
