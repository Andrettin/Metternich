import QtQuick
import QtQuick.Controls

Flickable {
	id: diplomatic_map
	contentWidth: metternich.map.diplomatic_map_image_size.width * scale_factor
	contentHeight: metternich.map.diplomatic_map_image_size.height * scale_factor
	boundsBehavior: Flickable.StopAtBounds
	clip: true
	
	enum Mode {
		Realm,
		Political,
		Treaty,
		Terrain,
		Cultural,
		Religious,
		TechnologyGroup,
		TradeZone,
		Temple,
		CulturalSociety,
		GovernmentType
	}
	
	property string ocean_suffix: ""
	property string domain_suffix: "0"
	property var selected_domain: null
	property int mode: DiplomaticMap.Mode.Realm
	property bool show_landless_domains: false
	readonly property var reference_domain: selected_domain ? selected_domain : (metternich.game.player_domain ? metternich.game.player_domain : null)
	
	Item {
		id: unscaled_diplomatic_map
		width: metternich.map.diplomatic_map_image_size.width
		height: metternich.map.diplomatic_map_image_size.height
		layer.enabled: true
		
		Rectangle {
			anchors.fill: parent
			color: metternich.defines.country_border_color
		}
		
		Image {
			id: ocean_image
			source: ocean_suffix.length > 0 ? ("image://diplomatic_map/ocean/" + ocean_suffix) : "image://empty/"
			cache: false
		}
		
		Image {
			id: empty_image //ownerless land
			source: ocean_suffix.length > 0 ? ("image://diplomatic_map/" + (diplomatic_map.mode === DiplomaticMap.Mode.Terrain ? "empty_terrain" : "empty") + "/" + domain_suffix) : "image://empty/"
			cache: false
		}
		
		Repeater {
			model: metternich.game.countries
			
			Image {
				id: domain_image
				x: diplomatic_map_image_rect.x
				y: diplomatic_map_image_rect.y
				source: visible ? ("image://diplomatic_map/" + domain.identifier + (diplomatic_map.mode === DiplomaticMap.Mode.Realm ? "/realm" : "") + (selected ? "/selected" : get_map_mode_suffix(diplomatic_map.mode, domain)) + "/" + domain_suffix) : "image://empty/"
				cache: false
				visible: domain && domain.game_data.provinces.length > 0 && (domain.game_data.diplomacy.is_independent() || diplomatic_map.mode !== DiplomaticMap.Mode.Realm)
				
				readonly property var domain: model.modelData
				readonly property bool selected: selected_domain === domain
				readonly property var diplomatic_map_image_rect: domain ? (diplomatic_map.mode === DiplomaticMap.Mode.Realm ? domain.game_data.diplomacy.realm_diplomatic_map_image_rect : domain.game_data.diplomacy.diplomatic_map_image_rect) : Qt.rect(0, 0, 0, 0)
			}
		}
		
		Image {
			id: exploration_image
			source: metternich.game.running ? "image://diplomatic_map/exploration" : "image://empty/"
			cache: false
		}
	}
	
	ScaledImage {
		id: scaled_diplomatic_map
		width: unscaled_diplomatic_map.width * scale_factor
		height: unscaled_diplomatic_map.height * scale_factor
        source: unscaled_diplomatic_map
	}
	
	Repeater {
		model: metternich.game.countries
		
		TinyText {
			id: domain_label
			text: domain ? domain.game_data.name : ""
			x: Math.floor(text_rect.x * metternich.map.diplomatic_map_tile_scale_double * scale_factor)
			y: Math.floor(text_rect.y * metternich.map.diplomatic_map_tile_scale_double * scale_factor)
			width: Math.floor(text_rect_width)
			height: Math.floor(text_rect_height)
			wrapMode: Text.WordWrap
			horizontalAlignment: contentWidth <= width ? Text.AlignHCenter : (diplomatic_map_image_rect.x === 0 ? Text.AlignLeft : ((diplomatic_map_image_rect.x + diplomatic_map_image_rect.width) >= metternich.map.diplomatic_map_image_size.width ? Text.AlignRight : Text.AlignHCenter))
			verticalAlignment: contentHeight <= height ? Text.AlignVCenter : (diplomatic_map_image_rect.y === 0 ? Text.AlignTop : ((diplomatic_map_image_rect.y + diplomatic_map_image_rect.height) >= metternich.map.diplomatic_map_image_size.height ? Text.AlignBottom : Text.AlignVCenter))
			font.pixelSize: Math.min(Math.max(Math.round(width * 10 / 7 / text.length), 8 * scale_factor), 12 * scale_factor)
			visible: domain && domain.game_data.provinces.length > 0 && (domain.game_data.diplomacy.is_independent() || diplomatic_map.mode !== DiplomaticMap.Mode.Realm) && (diplomatic_map.mode === DiplomaticMap.Mode.Realm || diplomatic_map.mode === DiplomaticMap.Mode.Political || diplomatic_map.mode === DiplomaticMap.Mode.Treaty) && !diplomatic_map.show_landless_domains && contentWidth <= (width * 1.5) && contentHeight <= (height * 2) && (metternich.game.player_domain === null || (domain.game_data.capital !== null && metternich.game.player_domain.game_data.is_tile_explored(domain.game_data.capital.game_data.tile_pos)))
					
			readonly property var domain: model.modelData
			readonly property var diplomatic_map_image_rect: domain ? (diplomatic_map.mode === DiplomaticMap.Mode.Realm ? domain.game_data.diplomacy.realm_diplomatic_map_image_rect : domain.game_data.diplomacy.diplomatic_map_image_rect) : Qt.rect(0, 0, 0, 0)
			readonly property var text_rect: domain ? (diplomatic_map.mode === DiplomaticMap.Mode.Realm ? domain.game_data.realm_text_rect : domain.game_data.text_rect) : Qt.rect(0, 0, 0, 0)
			readonly property int text_rect_width: Math.floor(text_rect.width * metternich.map.diplomatic_map_tile_scale_double * scale_factor)
			readonly property int text_rect_height: Math.floor(text_rect.height * metternich.map.diplomatic_map_tile_scale_double * scale_factor)
		}
	}
	
	MouseArea {
		width: diplomatic_map.contentWidth
		height: diplomatic_map.contentHeight
		hoverEnabled: true
		
		onReleased: function (mouse) {
			metternich.defines.click_sound.play()
			
			var province = metternich.map.get_tile_province(Qt.point(Math.floor(mouse.x / metternich.map.diplomatic_map_tile_scale_double / scale_factor), Math.floor(mouse.y / metternich.map.diplomatic_map_tile_scale_double / scale_factor)))
			
			if (province === null) {
				diplomatic_map.selected_domain = null
				return
			}
			
			if (metternich.game.player_domain !== null && !metternich.game.player_domain.game_data.is_province_explored(province)) {
				diplomatic_map.selected_domain = null
				return
			}
			
			var domain = province.game_data.owner
			if (diplomatic_map.mode === DiplomaticMap.Mode.Realm && domain !== null) {
				domain = domain.game_data.realm
			}
			
			if (diplomatic_map.selected_domain === domain) {
				diplomatic_map.selected_domain = null
			} else {
				diplomatic_map.selected_domain = domain
			}
		}
		
		onPositionChanged: function (mouse) {
			if (typeof status_text !== 'undefined') {
				var province = metternich.map.get_tile_province(Qt.point(Math.floor(mouse.x / metternich.map.diplomatic_map_tile_scale_double / scale_factor), Math.floor(mouse.y / metternich.map.diplomatic_map_tile_scale_double / scale_factor)))
				
				if (metternich.game.player_domain !== null && province !== null && !metternich.game.player_domain.game_data.is_province_explored(province)) {
					status_text = "Unexplored"
				} else if (province !== null) {
					status_text = get_status_text(province)
				} else {
					status_text = ""
				}
			}
		}
	}
	
	//icons for domains which don't own any provinces
	Repeater {
		model: metternich.game.domains
		
		Item {
			id: site_icon_area
			x: site ? Math.floor(site.game_data.tile_pos.x * metternich.map.diplomatic_map_tile_scale_double * scale_factor) - Math.floor(width / 2) : 0
			y: site ? Math.floor(site.game_data.tile_pos.y * metternich.map.diplomatic_map_tile_scale_double * scale_factor) - Math.floor(height / 2) : 0
			width: site_icon.width + 4 * scale_factor
			height: site_icon.height + 4 * scale_factor
			visible: site !== null && domain !== null && domain.game_data.provinces.length === 0 && diplomatic_map.show_landless_domains && (metternich.game.player_domain === null || metternich.game.player_domain.game_data.is_tile_explored(site.game_data.tile_pos))
			
			readonly property var domain: model.modelData
			readonly property var site: domain ? domain.game_data.capital : null
			readonly property bool selected: selected_domain === domain
			readonly property var holding_type: site ? site.game_data.holding_type : null
			
			Rectangle {
				id: site_domain_color_circle
				width: site_icon_area.width
				height: site_icon_area.height
				radius: width / 2
				color: selected ? metternich.defines.selected_domain_color : (site && site.game_data.owner ? site.game_data.owner.color : "transparent")
			}
			
			Image {
				id: site_icon
				anchors.verticalCenter: parent.verticalCenter
				anchors.horizontalCenter: parent.horizontalCenter
				source: holding_type ? ("image://icon/" + holding_type.icon.identifier) : "image://empty/"
			}
			
			MouseArea {
				id: site_mouse_area
				anchors.fill: parent
				hoverEnabled: true
				
				onClicked: {
					metternich.defines.click_sound.play()
					
					if (selected) {
						diplomatic_map.selected_domain = null
					} else {
						diplomatic_map.selected_domain = domain
					}
				}
				
				onContainsMouseChanged: {
					if (typeof status_text !== 'undefined') {
						var text = domain.game_data.titled_name
						
						if (containsMouse) {
							status_text = text
						} else {
							if (status_text === text) {
								status_text = ""
							}
						}
					}
				}
			}
		}
	}
	
	Repeater {
		model: reference_domain ? reference_domain.game_data.diplomacy.consulates : []
		
		Image {
			id: consulate_icon
			x: other_domain_capital ? Math.floor(other_domain_capital.game_data.tile_pos.x * metternich.map.diplomatic_map_tile_scale_double * scale_factor - width / 2) : 0
			y: other_domain_capital ? Math.floor(other_domain_capital.game_data.tile_pos.y * metternich.map.diplomatic_map_tile_scale_double * scale_factor - height / 2) : 0
			source: "image://icon/" + consulate.icon.identifier
			visible: diplomatic_map.mode === DiplomaticMap.Mode.Treaty
			
			readonly property var other_domain: model.modelData.key
			readonly property var other_domain_capital: other_domain.game_data.capital
			readonly property var consulate: model.modelData.value
			
			MouseArea {
				id: consulate_mouse_area
				anchors.fill: parent
				hoverEnabled: true
				
				onClicked: {
					metternich.defines.click_sound.play()
					diplomatic_map.selected_domain = other_domain
				}
			}
			
			CustomTooltip {
				text: small_text(consulate.name)
				visible: consulate_mouse_area.containsMouse
			}
		}
	}
	
	function center_on_tile(tile_x, tile_y) {
		var pixel_x = Math.round(tile_x * metternich.map.diplomatic_map_tile_scale_double * scale_factor - diplomatic_map.width / 2)
		var pixel_y = Math.round(tile_y * metternich.map.diplomatic_map_tile_scale_double * scale_factor - diplomatic_map.height / 2)
		
		diplomatic_map.contentX = Math.min(Math.max(pixel_x, 0), diplomatic_map.contentWidth - diplomatic_map.width)
		diplomatic_map.contentY = Math.min(Math.max(pixel_y, 0), diplomatic_map.contentHeight - diplomatic_map.height)
	}
	
	function center_on_selected_domain_capital() {
		var capital = selected_domain.game_data.capital
		
		if (capital === null) {
			return
		}
		
		var capital_game_data = capital.game_data
		var capital_x = capital_game_data.tile_pos.x
		var capital_y = capital_game_data.tile_pos.y
		center_on_tile(capital_x, capital_y)
	}
	
	function get_map_mode_suffix(mode, domain) {
		switch (mode) {
			case DiplomaticMap.Mode.Treaty:
				if (reference_domain !== null) {
					return "/diplomatic/" + reference_domain.game_data.diplomacy.get_diplomacy_state_diplomatic_map_suffix(domain)
				}
				break
			case DiplomaticMap.Mode.Terrain:
				return "/terrain"
			case DiplomaticMap.Mode.Cultural:
				return "/cultural"
			case DiplomaticMap.Mode.Religious:
				return "/religious"
			case DiplomaticMap.Mode.TechnologyGroup:
				return "/technology_group"
			case DiplomaticMap.Mode.TradeZone:
				return "/trade_zone"
			case DiplomaticMap.Mode.Temple:
				return "/temple"
			case DiplomaticMap.Mode.CulturalSociety:
				return "/cultural_society"
			case DiplomaticMap.Mode.GovernmentType:
				return "/government_type"
		}
		
		return ""
	}
	
	function get_status_text(province) {
		if (province === null) {
			return ""
		}
		
		var domain = province.game_data.owner
		
		switch (diplomatic_map.mode) {
			case DiplomaticMap.Mode.Realm:
				if (domain !== null) {
					return domain.game_data.realm.game_data.titled_name
				}
				break
			case DiplomaticMap.Mode.Political:
			case DiplomaticMap.Mode.Treaty:
				if (domain !== null) {
					return domain.game_data.titled_name
				}
				break
			case DiplomaticMap.Mode.Terrain:
				return province.map_data.terrain.name
			case DiplomaticMap.Mode.Cultural:
				if (province.game_data.culture !== null) {
					return province.game_data.culture.name
				}
				break
			case DiplomaticMap.Mode.Religious:
				if (province.game_data.religion !== null) {
					return province.game_data.religion.name
				}
				break
			case DiplomaticMap.Mode.TechnologyGroup:
				if (province.game_data.culture !== null && province.game_data.culture.technology_group !== null) {
					return province.game_data.culture.technology_group.name
				}
				break
			case DiplomaticMap.Mode.TradeZone:
				if (province.game_data.trade_zone_domain !== null && domain !== null) {
					return province.game_data.trade_zone_domain.game_data.titled_name
				}
				break
			case DiplomaticMap.Mode.Temple:
				if (province.game_data.temple_domain !== null && domain !== null) {
					return province.game_data.temple_domain.game_data.titled_name
				}
				break
			case DiplomaticMap.Mode.CulturalSociety:
				if (province.game_data.cultural_society_domain !== null && domain !== null) {
					return province.game_data.cultural_society_domain.game_data.titled_name
				}
				break
			case DiplomaticMap.Mode.GovernmentType:
				if (domain !== null && domain.game_data.government_type !== null) {
					return domain.game_data.government_type.name
				}
				break
		}
		
		return ""
	}
}
