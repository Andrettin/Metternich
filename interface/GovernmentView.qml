import QtQuick
import QtQuick.Controls
import "./dialogs"

Item {
	id: government_view
	
	Flickable {
		id: government_view_flickable
		anchors.fill: parent
		contentHeight: contentItem.childrenRect.height + government_type_row.anchors.topMargin
		boundsBehavior: Flickable.StopAtBounds
		clip: true
		
		Row {
			id: government_type_row
			anchors.top: parent.top
			anchors.topMargin: 16 * scale_factor
			anchors.horizontalCenter: parent.horizontalCenter
			spacing: 16 * scale_factor
			
			Column {
				spacing: 8 * scale_factor
				
				SmallText {
					id: government_type_label
					text: "Government Type"
					anchors.horizontalCenter: parent.horizontalCenter
					width: 128 * scale_factor
					horizontalAlignment: Text.AlignHCenter
				}
				
				CustomIconImage {
					id: government_type_icon
					anchors.horizontalCenter: parent.horizontalCenter
					icon_identifier: domain_game_data.government_type.icon.identifier
					name: domain_game_data.government_type.name
					description: modifier_string
					
					readonly property string modifier_string: domain_game_data.government_type.get_modifier_string(domain)
				}
			}
			
			Column {
				spacing: 8 * scale_factor
				
				SmallText {
					id: domain_tier_label
					text: "Tier"
					anchors.horizontalCenter: parent.horizontalCenter
					width: 128 * scale_factor
					horizontalAlignment: Text.AlignHCenter
				}
				
				CustomIconImage {
					id: domain_tier_icon
					anchors.horizontalCenter: parent.horizontalCenter
					icon_identifier: domain_tier_data.icon.identifier
					name: domain_tier_data.name
					description: modifier_string
					
					readonly property var domain_tier_data: metternich.get_domain_tier_data(domain_game_data.tier)
					readonly property string modifier_string: domain_tier_data.get_modifier_string(domain)
				}
			}
		}
		
		SmallText {
			id: domain_modifiers_label
			text: "Modifiers"
			anchors.top: government_type_row.bottom
			anchors.topMargin: 16 * scale_factor
			anchors.horizontalCenter: parent.horizontalCenter
			visible: scripted_modifier_row.visible
		}
		
		ScriptedModifierRow {
			id: scripted_modifier_row
			anchors.top: domain_modifiers_label.bottom
			anchors.topMargin: 8 * scale_factor
			anchors.horizontalCenter: parent.horizontalCenter
			scope: domain
			visible: domain && domain.game_data.scripted_modifiers.length > 0
		}
		
		InstitutionPortraitGridItem {
			id: ruling_party_portrait
			anchors.top: scripted_modifier_row.visible ? scripted_modifier_row.bottom : government_type_row.bottom
			anchors.topMargin: 16 * scale_factor
			anchors.horizontalCenter: parent.horizontalCenter
			institution_type: metternich.defines.ruling_party_institution_type
		}
		
		Grid {
			id: institution_portrait_grid
			anchors.top: ruling_party_portrait.bottom
			anchors.topMargin: 8 * scale_factor
			anchors.horizontalCenter: parent.horizontalCenter
			columns: 4
			spacing: 8 * scale_factor
			
			Repeater {
				model: metternich.get_institution_types()
				
				InstitutionPortraitGridItem {
					institution_type: model.modelData
					visible: institution_type !== metternich.defines.ruling_party_institution_type && domain_government.get_available_institutions_qvariant_list(institution_type).length > 0
				}
			}
		}
		
		Grid {
			id: law_groups_grid
			anchors.top: institution_portrait_grid.bottom
			anchors.topMargin: 16 * scale_factor
			anchors.horizontalCenter: parent.horizontalCenter
			spacing: 16 * scale_factor
			columns: 4
			
			Repeater {
				model: domain_government.laws
				
				Item {
					id: law_group_item
					width: Math.max(law_group_label.width, laws_column.width)
					height: laws_column.y + laws_column.height
					
					readonly property var law_group: model.modelData.key
					readonly property var current_law: model.modelData.value
					readonly property var appointed_law: domain_government.appointed_ideas.length > 0 ? domain_government.get_appointed_idea_qobject(law_group) : null //the check here is for the sake of property binding
					
					SmallText {
						id: law_group_label
						text: law_group.name
						anchors.top: parent.top
						anchors.horizontalCenter: parent.horizontalCenter
					}
					
					Column {
						id: laws_column
						anchors.top: law_group_label.bottom
						anchors.topMargin: 4 * scale_factor
						anchors.horizontalCenter: parent.horizontalCenter
						
						Repeater {
							model: law_group.laws
							
							CustomCheckBox {
								text: law.name
								tristate: true
								checkState: law === current_law ? Qt.Checked : (law === appointed_law ? Qt.PartiallyChecked : Qt.Unchecked)
								visible: domain_government.laws.length > 0 && domain_government.can_have_law(law)
								nextCheckState: function() {
									if (law === current_law) {
										return Qt.Checked
									}
									
									if (law === appointed_law) {
										return Qt.Unchecked
									}
									
									if (domain_government.can_appoint_idea_qobject(law)) {
										return Qt.PartiallyChecked
									}
									
									metternich.defines.error_sound.play() //cannot enact law
									return Qt.Unchecked
								}
								onCheckStateChanged: {
									if (law === current_law) {
										return
									}
									
									if (law === appointed_law && checkState === Qt.Unchecked) {
										domain_government.appoint_idea_qobject(current_law)
									} else if (checkState === Qt.PartiallyChecked) {
										domain_government.appoint_idea_qobject(law)
									}
									
									update_status_text()
								}
								onHoveredChanged: {
									update_status_text()
								}
								
								function update_status_text() {
									var text = ""
									var middle_text = ""
									if (law === appointed_law) {
										text = "Enacting"
									}
									
									var ungainable_reason = domain_government.can_gain_law_qstring(law)
									if (ungainable_reason.length === 0 || law === current_law || law === appointed_law) {
										if (law !== current_law && law !== appointed_law) {
											text = costs_string
										}
										middle_text = modifier_string
									} else {
										text = format_text(ungainable_reason)
									}
									
									if (hovered) {
										status_text = text
										middle_status_text = middle_text
									} else if (status_text === text && middle_status_text === middle_text) {
										status_text = ""
										middle_status_text = ""
									}
								}
								
								readonly property var law: model.modelData
								readonly property string costs_string: law !== current_law ? ("Costs: " + law.get_commodity_costs_for_domain_qstring(domain)) : ""
								readonly property string modifier_string: format_text(law.get_modifier_qstring(domain))
							}
						}
					}
				}
			}
		}
	}
	
	DeityChoiceDialog {
		id: deity_choice_dialog
	}
	
	InstitutionChoiceDialog {
		id: institution_choice_dialog
	}
}
