#include "e/ui.h"
#include "e/runtime.h"
#include <cassert>
#include <cmath>
#include <string>
#include <thread>

static int renderedRects=0, renderedTexts=0, renderedImages=0, renderedCircles=0, renderedGradients=0, renderedLines=0;
static void fillRect(void*,float,float,float,float,uint32_t,float,float,float,float){++renderedRects;}
static void drawText(void*,const char*,float,float,float,float,float,uint32_t,float,float,float,float){++renderedTexts;}
static void drawImage(void*,int64_t,float,float,float,float,float,float,float,float){++renderedImages;}
static void fillCircle(void*,float,float,float,uint32_t,float,float,float,float){++renderedCircles;}
static void fillGradient(void*,float,float,float,float,uint32_t,uint32_t,float,float,float,float){++renderedGradients;}
static void drawLine(void*,float,float,float,float,float,uint32_t,float,float,float,float){++renderedLines;}

int main() {
    const auto context=e_ui_create();
    assert(context!=0);
    bool rejectedCrossThreadAccess = false;
    std::thread wrongThread([&] {
        rejectedCrossThreadAccess =
            e_ui_view_create(context, SWAN_UI_VIEW) == 0;
        e_ui_destroy(context);
    });
    wrongThread.join();
    assert(rejectedCrossThreadAccess);
    const auto root=e_ui_view_create(context,SWAN_UI_VSTACK);
    const auto title=e_ui_view_create(context,SWAN_UI_TEXT);
    const auto button=e_ui_view_create(context,SWAN_UI_BUTTON);
    assert(root && title && button);
    assert(e_ui_set_text(context,title,"Swan OS"));
    assert(e_ui_set_text(context,button,"Open settings"));
    assert(e_ui_set_accessibility_hint(context,button,"Opens the system settings panel"));
    assert(std::string(e_ui_accessibility_label(context,button))=="Open settings");
    assert(std::string(e_ui_accessibility_role(context,button))=="button");
    assert(e_ui_set_accessibility_label(context,button,"System settings"));
    assert(std::string(e_ui_accessibility_label(context,button))=="System settings");
    assert(std::string(e_ui_accessibility_hint(context,button))=="Opens the system settings panel");
    assert(e_ui_set_background(context,button,0xff336699u));
    assert(e_ui_set_action(context,button,42));
    assert(e_ui_set_frame(context,button,180,48));
    assert(e_ui_set_padding(context,root,12,12,12,12));
    assert(e_ui_set_spacing(context,root,8));
    assert(e_ui_view_add(context,root,title));
    assert(e_ui_accessibility_child_count(context,root)==1);
    assert(e_ui_accessibility_child_at(context,root,0)==title);
    assert(e_ui_accessibility_child_at(context,root,-1)==0);
    assert(e_ui_accessibility_child_at(context,root,1)==0);
    assert(e_ui_view_add(context,root,button));
    assert(e_ui_set_root(context,root));
    assert(e_ui_layout(context,640,480,0xff101820u));
    assert(e_ui_command_count(context)>=4);
    float x=0,y=0,w=0,h=0;
    assert(e_ui_view_bounds(context,button,&x,&y,&w,&h));
    assert(w==180 && h==48);
    assert(e_ui_pointer_down(context,x+2,y+2)==0);
    assert(e_ui_pointer_up(context,x+2,y+2)==42);
    assert(e_ui_pointer_down(context,x+2,y+2)==0);
    assert(e_ui_pointer_up(context,639,479)==0);
    e_ui_command cmd{};
    assert(e_ui_command_get(context,0,&cmd));
    assert(!e_ui_command_get(context,-1,&cmd));
    assert(!e_ui_set_font_size(context,title,-1));
    const auto field=e_ui_view_create(context,SWAN_UI_TEXT_FIELD);
    const auto toggle=e_ui_view_create(context,SWAN_UI_TOGGLE);
    const auto slider=e_ui_view_create(context,SWAN_UI_SLIDER);
    assert(field && toggle && slider);
    assert(e_ui_set_placeholder(context,field,"Search"));
    const auto fieldState=e_ui_text_state_create(context,"");
    assert(fieldState);
    assert(e_ui_bind_text(context,field,fieldState));
    assert(std::string(e_ui_text_state_get(context,fieldState))=="");
    assert(std::string(e_ui_text_value(context,field))=="");
    assert(e_ui_set_toggle(context,toggle,1));
    assert(e_ui_set_action(context,toggle,84));
    assert(e_ui_get_toggle(context,toggle)==1);
    const auto sliderState=e_ui_state_create(context,0.25);
    const auto toggleState=e_ui_state_create(context,1.0);
    assert(sliderState && toggleState);
    assert(e_ui_set_value(context,slider,0.75f,0.0f,1.0f));
    assert(e_ui_bind_value(context,slider,sliderState));
    assert(std::fabs(e_ui_get_value(context,slider)-0.25)<0.001);
    assert(e_ui_bind_value(context,toggle,toggleState));
    assert(e_ui_get_toggle(context,toggle)==1);
    assert(e_ui_state_set(context,sliderState,0.6));
    assert(std::fabs(e_ui_get_value(context,slider)-0.6)<0.001);
    assert(std::fabs(e_ui_state_get(context,sliderState)-0.6)<0.001);
    assert(e_ui_state_set(context,toggleState,0.0));
    assert(e_ui_get_toggle(context,toggle)==0);
    assert(e_ui_state_get(context,toggleState)==0.0);
    assert(e_ui_set_value(context,slider,0.75f,0.0f,1.0f));
    assert(std::fabs(e_ui_state_get(context,sliderState)-0.75)<0.001);
    assert(std::fabs(e_ui_get_value(context,slider)-0.75f)<0.001f);
    assert(!e_ui_set_value(context,slider,1.0f,2.0f,1.0f));
    assert(e_ui_view_add(context,root,field));
    assert(e_ui_view_add(context,root,toggle));
    assert(e_ui_view_add(context,root,slider));
    assert(e_ui_layout(context,640,480,0xff101820u));
    e_ui_renderer renderer{};
    renderer.fill_rect=fillRect; renderer.draw_text=drawText; renderer.draw_image=drawImage;
    renderer.fill_circle=fillCircle; renderer.fill_linear_gradient=fillGradient; renderer.draw_line=drawLine;
    assert(e_ui_render(context,&renderer));
    assert(renderedRects>0 && renderedTexts>0);
    const auto circle=e_ui_view_create(context,SWAN_UI_CIRCLE);
    const auto gradient=e_ui_view_create(context,SWAN_UI_LINEAR_GRADIENT);
    assert(circle && gradient);
    assert(e_ui_set_background(context,circle,0xff00ff00u));
    assert(e_ui_set_background(context,gradient,0xff112233u));
    assert(e_ui_set_foreground(context,gradient,0xffabcdefu));
    assert(e_ui_set_frame(context,circle,40,40));
    assert(e_ui_set_frame(context,gradient,100,20));
    assert(e_ui_view_add(context,root,circle));
    assert(e_ui_view_add(context,root,gradient));
    assert(e_ui_layout(context,640,480,0xff101820u));
    assert(e_ui_render(context,&renderer));
    assert(renderedCircles==1 && renderedGradients==1);
    const auto path=e_ui_view_create(context,SWAN_UI_PATH);
    assert(path);
    assert(e_ui_set_foreground(context,path,0xffff0000u));
    assert(e_ui_set_line_width(context,path,3.0));
    assert(e_ui_set_frame(context,path,80,80));
    assert(e_ui_path_move_to(context,path,0,0));
    assert(e_ui_path_line_to(context,path,40,0));
    assert(e_ui_path_line_to(context,path,40,40));
    assert(e_ui_view_add(context,root,path));
    assert(e_ui_layout(context,640,480,0));
    assert(e_ui_render(context,&renderer));
    assert(renderedLines>=2); // Path segments plus any active focus outline.
    const auto grid=e_ui_view_create(context,SWAN_UI_GRID);
    const auto cellA=e_ui_view_create(context,SWAN_UI_TEXT);
    const auto cellB=e_ui_view_create(context,SWAN_UI_TEXT);
    assert(grid && cellA && cellB);
    assert(e_ui_set_frame(context,grid,200,100));
    assert(e_ui_set_grid_columns(context,grid,2));
    assert(e_ui_view_add(context,root,grid));
    assert(e_ui_view_add(context,grid,cellA));
    assert(e_ui_view_add(context,grid,cellB));
    assert(e_ui_layout(context,640,480,0));
    float ax=0,ay=0,aw=0,ah=0,bx=0,by=0,bw=0,bh=0;
    assert(e_ui_view_bounds(context,cellA,&ax,&ay,&aw,&ah));
    assert(e_ui_view_bounds(context,cellB,&bx,&by,&bw,&bh));
    assert(bx>ax && std::fabs(by-ay)<0.01f);
    const auto navigation=e_ui_view_create(context,SWAN_UI_NAVIGATION_STACK);
    const auto pageOne=e_ui_view_create(context,SWAN_UI_TEXT);
    const auto pageTwo=e_ui_view_create(context,SWAN_UI_TEXT);
    assert(navigation && pageOne && pageTwo);
    assert(e_ui_set_text(context,pageOne,"Page one"));
    assert(e_ui_set_text(context,pageTwo,"Page two"));
    assert(e_ui_view_add(context,navigation,pageOne));
    assert(e_ui_navigation_depth(context,navigation)==1);
    assert(e_ui_view_add(context,navigation,pageTwo));
    assert(e_ui_navigation_depth(context,navigation)==2);
    assert(e_ui_set_root(context,navigation));
    assert(e_ui_layout(context,320,240,0));
    bool pageOneVisible=false,pageTwoVisible=false;
    for(int64_t i=0;i<e_ui_command_count(context);++i) {
        e_ui_command command{}; assert(e_ui_command_get(context,i,&command));
        if(command.view==pageOne) pageOneVisible=true;
        if(command.view==pageTwo) pageTwoVisible=true;
    }
    assert(!pageOneVisible && pageTwoVisible);
    assert(e_ui_navigation_pop(context,navigation));
    assert(e_ui_navigation_depth(context,navigation)==1);
    assert(e_ui_layout(context,320,240,0));
    pageOneVisible=false; pageTwoVisible=false;
    for(int64_t i=0;i<e_ui_command_count(context);++i) {
        e_ui_command command{}; assert(e_ui_command_get(context,i,&command));
        if(command.view==pageOne) pageOneVisible=true;
        if(command.view==pageTwo) pageTwoVisible=true;
    }
    assert(pageOneVisible && !pageTwoVisible);
    assert(!e_ui_navigation_pop(context,navigation));
    const auto modal=e_ui_view_create(context,SWAN_UI_VIEW);
    const auto modalButton=e_ui_view_create(context,SWAN_UI_BUTTON);
    assert(modal && modalButton);
    assert(e_ui_set_frame(context,modal,200,100));
    assert(e_ui_set_text(context,modalButton,"Confirm"));
    assert(e_ui_set_action(context,modalButton,77));
    assert(e_ui_view_add(context,modal,modalButton));
    assert(e_ui_present_sheet(context,modal));
    assert(!e_ui_text_input(context,"blocked"));
    assert(e_ui_layout(context,320,240,0));
    bool modalVisible=false;
    for(int64_t i=0;i<e_ui_command_count(context);++i) {
        e_ui_command command{}; assert(e_ui_command_get(context,i,&command));
        if(command.view==modalButton) modalVisible=true;
    }
    assert(modalVisible);
    assert(e_ui_view_bounds(context,modalButton,&x,&y,&w,&h));
    assert(e_ui_pointer_down(context,x+2,y+2)==0);
    assert(e_ui_pointer_up(context,x+2,y+2)==77);
    assert(e_ui_dismiss_sheet(context));
    assert(!e_ui_dismiss_sheet(context));
    assert(e_ui_layout(context,320,240,0));
    assert(e_ui_set_root(context,root));
    assert(e_ui_layout(context,640,480,0xff101820u));
    assert(e_ui_view_bounds(context,field,&x,&y,&w,&h));
    assert(e_ui_pointer_down(context,x+2,y+2)==field);
    assert(e_ui_text_input(context,"abc"));
    assert(std::string(e_ui_text_value(context,field))=="abc");
    assert(std::string(e_ui_text_state_get(context,fieldState))=="abc");
    assert(e_ui_text_backspace(context));
    assert(std::string(e_ui_text_value(context,field))=="ab");
    assert(std::string(e_ui_text_state_get(context,fieldState))=="ab");
    assert(e_ui_text_state_set(context,fieldState,"external update"));
    assert(std::string(e_ui_text_value(context,field))=="external update");
    assert(e_ui_view_bounds(context,toggle,&x,&y,&w,&h));
    assert(e_ui_pointer_down(context,x+2,y+2)==0);
    assert(e_ui_pointer_up(context,x+2,y+2)==84);
    assert(e_ui_get_toggle(context,toggle)==1);
    assert(e_ui_state_get(context,toggleState)==1.0);
    assert(e_ui_view_bounds(context,slider,&x,&y,&w,&h));
    assert(e_ui_pointer_down(context,x+1,y+h/2)==0);
    assert(e_ui_pointer_move(context,x+w*0.4,y+h/2));
    assert(std::fabs(e_ui_get_value(context,slider)-0.4)<0.01);
    assert(std::fabs(e_ui_state_get(context,sliderState)-0.4)<0.01);
    assert(e_ui_pointer_move(context,x+w*0.8,y+h/2));
    assert(std::fabs(e_ui_get_value(context,slider)-0.8)<0.01);
    assert(std::fabs(e_ui_state_get(context,sliderState)-0.8)<0.01);
    assert(e_ui_pointer_up(context,x+w*0.8,y+h/2)==0);
    assert(e_ui_get_value(context,slider)>0.79 && e_ui_get_value(context,slider)<0.81);
    assert(e_ui_pointer_down(context,x+w/2,y+h/2)==0);
    assert(e_ui_pointer_up(context,639,479)==0);
    assert(e_ui_get_value(context,slider)>0.79 && e_ui_get_value(context,slider)<0.81);
    const auto scroll=e_ui_view_create(context,SWAN_UI_SCROLL_VIEW);
    assert(scroll);
    assert(e_ui_set_frame(context,scroll,200,60));
    assert(e_ui_view_add(context,root,scroll));
    e_ui_handle firstRow=0;
    for(int n=0;n<5;++n) {
        const auto row=e_ui_view_create(context,n==0?SWAN_UI_BUTTON:SWAN_UI_TEXT);
        if(n==0) firstRow=row;
        assert(row && e_ui_set_text(context,row,"row"));
        if(n==0) assert(e_ui_set_action(context,row,99));
        assert(e_ui_view_add(context,scroll,row));
    }
    assert(e_ui_layout(context,640,480,0xff101820u));
    assert(e_ui_scroll_by(context,scroll,20));
    assert(e_ui_view_bounds(context,scroll,&x,&y,&w,&h));
    float rowX=0,rowY=0,rowW=0,rowH=0;
    assert(e_ui_view_bounds(context,firstRow,&rowX,&rowY,&rowW,&rowH));
    assert(rowY<y);
    assert(e_ui_pointer_down(context,rowX+2,rowY+2)==0);
    assert(e_ui_pointer_up(context,rowX+2,rowY+2)==0);
    bool foundClippedRow=false;
    for(int64_t index=0;index<e_ui_command_count(context);++index) {
        e_ui_command command{};
        assert(e_ui_command_get(context,index,&command));
        if(command.view==firstRow) {
            assert(command.clip_x>=x-0.01f && command.clip_y>=y-0.01f);
            assert(command.clip_x+command.clip_width<=x+w+0.01f);
            assert(command.clip_y+command.clip_height<=y+h+0.01f);
            assert(command.clip_width>=0.0f && command.clip_height>=0.0f);
            foundClippedRow=true;
        }
    }
    assert(foundClippedRow);
    assert(w==200 && h==60);
    assert(e_ui_scroll_by(context,scroll,100000));
    assert(e_ui_scroll_by(context,scroll,-100000));
    // Keyboard focus wraps in tree order and activates controls.
    assert(e_ui_focus_next(context,false)==button);
    assert(e_ui_focused_view(context)==button);
    assert(e_ui_key_down(context,SWAN_UI_KEY_TAB));
    assert(e_ui_focused_view(context)==field);
    assert(e_ui_key_down(context,SWAN_UI_KEY_TAB));
    assert(e_ui_focused_view(context)==toggle);
    const auto keyboardAction=e_ui_key_down(context,SWAN_UI_KEY_SPACE);
    assert(keyboardAction==84);
    assert(e_ui_get_toggle(context,toggle)==0);
    assert(e_ui_state_get(context,toggleState)==0.0);
    assert(e_ui_focus_next(context,true)==field);
    assert(e_ui_key_down(context,SWAN_UI_KEY_TAB));
    assert(e_ui_focused_view(context)==toggle);
    assert(e_ui_present_sheet(context,modal));
    assert(e_ui_key_down(context,SWAN_UI_KEY_ESCAPE));
    assert(!e_ui_dismiss_sheet(context));
    assert(e_ui_view_add(context,field,root)==0);
    e_ui_destroy(context);
    assert(e_ui_command_count(context)==0);

    // Managed runs are default-deny for UI access; explicit UI capability
    // grants enable the same host API.
    SwanRuntimeContext* deniedUi = e_runtime_create(nullptr);
    assert(deniedUi);
    e_runtime_set_current(deniedUi);
    assert(e_ui_create() == 0);
    SwanRuntimeError runtimeError{};
    assert(e_runtime_get_error(deniedUi, &runtimeError));
    assert(runtimeError.kind == SWAN_RUNTIME_ERROR_CAPABILITY);
    e_runtime_clear_error(deniedUi);
    e_runtime_set_current(nullptr);
    const auto preexistingUi = e_ui_create();
    assert(preexistingUi != 0);
    e_runtime_set_current(deniedUi);
    assert(e_ui_view_create(preexistingUi, SWAN_UI_VIEW) == 0);
    assert(e_runtime_get_error(deniedUi, &runtimeError));
    assert(runtimeError.kind == SWAN_RUNTIME_ERROR_CAPABILITY);
    e_runtime_set_current(nullptr);
    e_ui_destroy(preexistingUi);
    e_runtime_destroy(deniedUi);

    SwanRuntimeConfig uiConfig{};
    uiConfig.capabilities = SWAN_CAPABILITY_UI;
    SwanRuntimeContext* allowedUi = e_runtime_create(&uiConfig);
    assert(allowedUi);
    e_runtime_set_current(allowedUi);
    const auto permittedUi = e_ui_create();
    assert(permittedUi != 0);
    assert(e_ui_view_create(permittedUi, SWAN_UI_VIEW) != 0);
    e_runtime_set_current(nullptr);
    // Runtime teardown automatically releases UI contexts registered by the
    // active run, even when the host omitted an explicit e_ui_destroy.
    e_runtime_destroy(allowedUi);
    assert(e_ui_view_create(permittedUi, SWAN_UI_VIEW) == 0);
    e_ui_destroy(permittedUi);
}
