import QtQuick
import QtQuick.Controls

Rectangle {
	id: bottom_panel
	color: interface_background_color
	height: 192 * scale_factor
	clip: true
	
	readonly property var selected_domain_ruler: selected_domain_game_data ? selected_domain_game_data.government.ruler : null
	readonly property var selected_domain_population: selected_domain_game_data ? (selected_domain_game_data.provinces.length > 0 ? (diplomatic_map.mode === DiplomaticMap.Mode.Realm ? selected_domain_game_data.realm_population : selected_domain_game_data.country_population) : selected_domain_game_data.population) : null
	
	PanelTiledBackground {
	}
	
	Rectangle {
		color: "gray"
		anchors.left: parent.left
		anchors.leftMargin: 15 * scale_factor
		anchors.right: parent.right
		anchors.rightMargin: 15 * scale_factor
		anchors.top: parent.top
		height: 1 * scale_factor
	}
	
	MouseArea {
		id: panel_mouse_area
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
	
	Grid {
		id: map_mode_button_grid
		anchors.top: parent.top
		anchors.topMargin: 8 * scale_factor
		anchors.right: parent.right
		anchors.rightMargin: 8 * scale_factor
		rows: 4
		spacing: 4 * scale_factor
		flow: Grid.TopToBottom
		layoutDirection: Qt.RightToLeft
		
		IconButton {
			id: realm_map_mode_button
			icon_identifier: "globe"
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
			highlighted: diplomatic_map.mode === DiplomaticMap.Mode.Treaty
			
			onClicked: {
				diplomatic_map.mode = DiplomaticMap.Mode.Treaty
				diplomatic_map_view.selected_diplomacy_state = -1
				diplomatic_map_view.selected_consulate = null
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
	
	Item {
		id: domain_name_area
		anchors.left: domain_text_area.left
		anchors.top: bottom_panel.top
		anchors.topMargin: 16 * scale_factor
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
		anchors.left: bottom_panel.left
		anchors.leftMargin: 16 * scale_factor
		anchors.top: domain_name_area.bottom
		anchors.topMargin: 6 * scale_factor
		anchors.bottom: parent.bottom
		width: domain_text_area_column.width
		contentWidth: contentItem.childrenRect.width
		contentHeight: contentItem.childrenRect.height
		boundsBehavior: Flickable.StopAtBounds
		clip: true
		
		Column {
			id: domain_text_area_column
			spacing: 4 * scale_factor
			width: Math.max(domain_text.width, domain_attribute_grid.width)
			
			SmallText {
				id: domain_text
				text: format_text(selected_domain && selected_domain_game_data && selected_domain_population ? (
					selected_domain_game_data.type_name
					+ (selected_domain_game_data.diplomacy.overlord ? (
						"\n" + selected_domain_game_data.diplomacy.subject_type.name + " of " + selected_domain_game_data.diplomacy.overlord.name
					) : "")
					+ "\n" + selected_domain_game_data.title_name
					+ (selected_domain_game_data.diplomacy.vassals.length > 0 ? ("\n" + number_string(selected_domain_game_data.diplomacy.vassals.length) + " " + (selected_domain_game_data.diplomacy.vassals.length > 1 ? "Vassals" : "Vassal")) : "")
					+ (selected_domain_game_data.provinces.length > 0 ? ("\n" + number_string(selected_domain_game_data.provinces.length) + " " + (selected_domain_game_data.provinces.length > 1 ? "Provinces" : "Province")) : "")
					+ "\n" + number_string(selected_domain_game_data.holding_count) + " " + (selected_domain_game_data.holding_count !== 1 ? "Holdings" : "Holding")
					+ ("\nScore: " + number_string(selected_domain_game_data.score) + " (#" + (selected_domain_game_data.score_rank + 1) + ")")
					+ ("\nDomain Power: " + number_string(selected_domain_game_data.domain_power))
					+ (population_visible ? ("\nPopulation: " + number_string(selected_domain_population.size)) : "")
					+ "\nLiteracy: " + selected_domain_population.literacy_rate + "%"
				) : "")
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
		text: selected_domain_ruler && selected_domain ? selected_domain_ruler.game_data.get_full_name_for_domain_qstring(selected_domain) : ""
		visible: ruler_portrait.visible
	}
	
	CharacterPortraitButton {
		id: ruler_portrait
		anchors.top: domain_text_area.top
		anchors.left: domain_text_area.left
		anchors.leftMargin: 256 * scale_factor
		character: selected_domain_ruler
			
		onHoveredChanged: {
			if (hovered) {
				status_text = selected_domain_ruler ? selected_domain_ruler.game_data.titled_name : ""
			} else {
				status_text = ""
			}
		}
	}
	
	SmallText {
		id: opinion_label
		anchors.top: ruler_portrait.bottom
		anchors.topMargin: 8 * scale_factor
		anchors.horizontalCenter: ruler_portrait.horizontalCenter
		text: selected_domain_ruler && selected_domain_ruler !== metternich.game.player_character ? ("Opinion of You: " + selected_domain_ruler.game_data.get_opinion_name_of(metternich.game.player_character) + " (" + selected_domain_ruler.game_data.get_opinion_of(metternich.game.player_character) + ")") : ""
		visible: ruler_portrait.visible && selected_domain_ruler !== null && metternich.game.player_character !== null && selected_domain_ruler !== metternich.game.player_character
	}
	
	TextButton {
		id: view_domain_history_button
		anchors.horizontalCenter: ruler_portrait.horizontalCenter
		anchors.top: opinion_label.visible ? opinion_label.bottom : ruler_portrait.bottom
		anchors.topMargin: 16 * scale_factor
		text: qsTr("View History")
		visible: ruler_portrait.visible && selected_domain && selected_domain.game_data.historical_rulers.length > 1
		
		onClicked: {
			domestic_view_mode = DomesticView.Mode.DomainHistory
			menu_stack.push("DomesticView.qml", {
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
		data_source: selected_domain_population
		visible: population_visible && data_source !== null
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
		data_source: selected_domain_population
		visible: population_visible && data_source !== null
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
		anchors.top: population_type_chart.top
		anchors.right: ideology_chart.left
		anchors.rightMargin: 16 * scale_factor
		data_source: selected_domain_population
		visible: population_visible && data_source !== null
	}
	
	SmallText {
		id: ideology_chart_label
		anchors.verticalCenter: ruler_label.verticalCenter
		anchors.horizontalCenter: ideology_chart.horizontalCenter
		text: "Ideology"
		visible: ideology_chart.visible
	}
	
	IdeologyChart {
		id: ideology_chart
		anchors.top: population_type_chart.top
		anchors.right: issue_chart.left
		anchors.rightMargin: 16 * scale_factor
		data_source: selected_domain_population
		visible: population_visible && data_source !== null
	}
	
	SmallText {
		id: issue_chart_label
		anchors.verticalCenter: ruler_label.verticalCenter
		anchors.horizontalCenter: issue_chart.horizontalCenter
		text: "Issues"
		visible: issue_chart.visible
	}
	
	IssueChart {
		id: issue_chart
		anchors.top: population_type_chart.top
		anchors.right: map_mode_button_grid.left
		anchors.rightMargin: 16 * scale_factor
		data_source: selected_domain_population
		visible: population_visible && data_source !== null
	}
	
	Row {
		id: diplomatic_actions_row
		anchors.top: parent.top
		anchors.topMargin: 8 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		spacing: 8 * scale_factor
		visible: diplomatic_map.mode === DiplomaticMap.Mode.Treaty && selected_domain === null
		
		IconButton {
			id: offer_peace_button
			icon_identifier: "philosophy"
			highlighted: diplomatic_map_view.selected_diplomacy_state === DiplomaticView.DiplomacyState.Peace
			
			onClicked: {
				if (diplomatic_map_view.selected_diplomacy_state === DiplomaticView.DiplomacyState.Peace) {
					diplomatic_map_view.selected_diplomacy_state = -1
				} else {
					diplomatic_map_view.selected_diplomacy_state = DiplomaticView.DiplomacyState.Peace
					diplomatic_map_view.selected_consulate = null
				}
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Offer Peace"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: declare_war_button
			icon_identifier: "crossed_sabers"
			highlighted: diplomatic_map_view.selected_diplomacy_state === DiplomaticView.DiplomacyState.War
			
			onClicked: {
				if (diplomatic_map_view.selected_diplomacy_state === DiplomaticView.DiplomacyState.War) {
					diplomatic_map_view.selected_diplomacy_state = -1
				} else {
					diplomatic_map_view.selected_diplomacy_state = DiplomaticView.DiplomacyState.War
					diplomatic_map_view.selected_consulate = null
				}
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Declare War"
				} else {
					status_text = ""
				}
			}
		}
	}
	
	Row {
		id: alliances_row
		anchors.top: diplomatic_actions_row.bottom
		anchors.topMargin: 8 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		spacing: 8 * scale_factor
		visible: diplomatic_actions_row.visible
		
		IconButton {
			id: offer_pact_button
			icon_identifier: "wall"
			highlighted: diplomatic_map_view.selected_diplomacy_state === DiplomaticView.DiplomacyState.NonAggressionPact
			
			onClicked: {
				if (diplomatic_map_view.selected_diplomacy_state === DiplomaticView.DiplomacyState.NonAggressionPact) {
					diplomatic_map_view.selected_diplomacy_state = -1
				} else {
					diplomatic_map_view.selected_diplomacy_state = DiplomaticView.DiplomacyState.NonAggressionPact
					diplomatic_map_view.selected_consulate = null
				}
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Offer Non-Aggression Pact"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: offer_alliance_button
			icon_identifier: "flag"
			highlighted: diplomatic_map_view.selected_diplomacy_state === DiplomaticView.DiplomacyState.Alliance
			
			onClicked: {
				if (diplomatic_map_view.selected_diplomacy_state === DiplomaticView.DiplomacyState.Alliance) {
					diplomatic_map_view.selected_diplomacy_state = -1
				} else {
					diplomatic_map_view.selected_diplomacy_state = DiplomaticView.DiplomacyState.Alliance
					diplomatic_map_view.selected_consulate = null
				}
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Offer Alliance"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: join_empire_button
			icon_identifier: "crown_imperial"
			highlighted: diplomatic_map_view.selected_diplomacy_state === DiplomaticView.DiplomacyState.Vassal
			
			onClicked: {
				if (diplomatic_map_view.selected_diplomacy_state === DiplomaticView.DiplomacyState.Vassal) {
					diplomatic_map_view.selected_diplomacy_state = -1
				} else {
					diplomatic_map_view.selected_diplomacy_state = DiplomaticView.DiplomacyState.Vassal
					diplomatic_map_view.selected_consulate = null
				}
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Invite to Join Empire"
				} else {
					status_text = ""
				}
			}
		}
	}
	
	Row {
		id: consulates_row
		anchors.top: alliances_row.bottom
		anchors.topMargin: 8 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		spacing: 8 * scale_factor
		visible: diplomatic_actions_row.visible
		
		IconButton {
			id: build_trade_consulate_button
			icon_identifier: "wealth"
			highlighted: diplomatic_map_view.selected_consulate === consulate
			
			readonly property var consulate: metternich.get_consulate("trade_consulate")
			
			onClicked: {
				if (diplomatic_map_view.selected_consulate === consulate) {
					diplomatic_map_view.selected_consulate = null
				} else {
					diplomatic_map_view.selected_consulate = consulate
					diplomatic_map_view.selected_diplomacy_state = -1
				}
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Build a Trade Consulate"
				} else {
					status_text = ""
				}
			}
		}
		
		IconButton {
			id: build_embassy_button
			icon_identifier: "treaty"
			highlighted: diplomatic_map_view.selected_consulate === consulate
			
			readonly property var consulate: metternich.get_consulate("embassy")
			
			onClicked: {
				if (diplomatic_map_view.selected_consulate === consulate) {
					diplomatic_map_view.selected_consulate = null
				} else {
					diplomatic_map_view.selected_consulate = consulate
					diplomatic_map_view.selected_diplomacy_state = -1
				}
			}
			
			onHoveredChanged: {
				if (hovered) {
					status_text = "Build an Embassy"
				} else {
					status_text = ""
				}
			}
		}
	}
	
	TextButton {
		id: back_button
		anchors.horizontalCenter: parent.horizontalCenter
		anchors.bottom: parent.bottom
		anchors.bottomMargin: 8 * scale_factor
		text: qsTr("Back")
		width: 64 * scale_factor
		height: 24 * scale_factor
		
		onClicked: {
			menu_stack.pop()
		}
	}
}
